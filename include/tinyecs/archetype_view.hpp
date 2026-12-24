#pragma once

#include <cstddef>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>

#include "pack.hpp"

namespace tinyecs {

	template<typename... T>
	class archetype_iterator {
	public:
		using iterator_concept = std::forward_iterator_tag;
		using iterator_category = std::forward_iterator_tag;
		using value_type = pack_t<T...>;
		using reference = pack_t<T&...>;
		using difference_type = std::ptrdiff_t;

		archetype_iterator() = default;
		archetype_iterator(std::tuple<T*...> columns, size_t idx = 0) : m_columns(columns), m_idx(idx) {}

		reference operator*() const {
			return std::apply([&](T*... columns) -> reference { return forward_pack(columns[m_idx]...); }, m_columns);
		}

		archetype_iterator& operator++() {
			++m_idx;
			return *this;
		}

		archetype_iterator operator++(int) {
			auto tmp = *this;
			++(*this);
			return tmp;
		}

		archetype_iterator& operator--() {
			--m_idx;
			return *this;
		}

		archetype_iterator operator--(int) {
			auto tmp = *this;
			--(*this);
			return tmp;
		}

		archetype_iterator& operator+=(difference_type n) {
			m_idx += n;
			return *this;
		}

		archetype_iterator& operator-=(difference_type n) {
			m_idx -= n;
			return *this;
		}

		friend archetype_iterator operator+(archetype_iterator it, difference_type n) {
			it += n;
			return it;
		}

		friend archetype_iterator operator+(difference_type n, archetype_iterator it) {
			it += n;
			return it;
		}

		friend archetype_iterator operator-(archetype_iterator it, difference_type n) {
			it -= n;
			return it;
		}

		friend difference_type operator-(const archetype_iterator& lhs, const archetype_iterator& rhs) {
			return difference_type(lhs.m_idx) - difference_type(rhs.m_idx);
		}

		friend bool operator==(const archetype_iterator<T...>& lhs, const archetype_iterator<T...>& rhs) { return lhs.m_idx == rhs.m_idx; }

	private:
		std::tuple<T*...> m_columns;
		size_t m_idx = 0;
	};

	template<typename... T>
	class archetype_view : public std::ranges::view_interface<archetype_view<T...>> {
	public:
		using element_type = pack_t<T...>;
		using value_type = pack_t<std::remove_const_t<T>...>;
		using size_type = size_t;
		using difference_type = ptrdiff_t;
		using reference = pack<T&...>;
		using const_reference = pack<const T&...>;
		using iterator = archetype_iterator<T...>;

		archetype_view(size_t size, T*... columns) : m_columns(columns...), m_size(size) {}

		iterator begin() const { return archetype_iterator<T...>(m_columns); }
		iterator end() const { return archetype_iterator<T...>({}, m_size); }

	private:
		std::tuple<T*...> m_columns;
		size_t m_size;
	};

} // namespace tinyecs
