#pragma once

#include <cstddef>
#include <iterator>
#include <ranges>
#include <span>
#include <utility>

#include "archetype.hpp"
#include "archetype_view.hpp"
#include "query.hpp"

namespace tinyecs {

	template<typename Archetype, typename... T>
	class world_view_iterator {
	public:
		using iterator_concept = std::random_access_iterator_tag;
		using iterator_category = std::random_access_iterator_tag;
		using value_type = archetype_view<T...>;
		using difference_type = std::ptrdiff_t;

		world_view_iterator() = default;
		world_view_iterator(const query_archetype_cache<std::remove_cvref_t<T>...>* it, Archetype* archetypes) :
		    m_archetype(it), m_archetypes(archetypes) {}

		value_type operator*() const {
			Archetype& archetype = m_archetypes[m_archetype->archetype_idx];
			return [&]<size_t... I>(std::index_sequence<I...>) {
				return value_type(archetype.size(), archetype.template column<T>(m_archetype->column_indices[I])...);
			}(std::make_index_sequence<sizeof...(T)>());
		}

		value_type operator[](difference_type n) const { return *(*this + n); }

		world_view_iterator& operator++() {
			++m_archetype;
			return *this;
		}

		world_view_iterator operator++(int) {
			auto tmp = *this;
			++(*this);
			return tmp;
		}

		world_view_iterator& operator--() {
			--m_archetype;
			return *this;
		}

		world_view_iterator operator--(int) {
			auto tmp = *this;
			--(*this);
			return tmp;
		}

		world_view_iterator& operator+=(difference_type n) {
			m_archetype += n;
			return *this;
		}

		world_view_iterator& operator-=(difference_type n) {
			m_archetype -= n;
			return *this;
		}

		friend world_view_iterator operator+(world_view_iterator it, difference_type n) {
			it += n;
			return it;
		}

		friend world_view_iterator operator+(difference_type n, world_view_iterator it) {
			it += n;
			return it;
		}

		friend world_view_iterator operator-(world_view_iterator it, difference_type n) {
			it -= n;
			return it;
		}

		friend difference_type operator-(const world_view_iterator& lhs, const world_view_iterator& rhs) { return lhs.m_archetype - rhs.m_archetype; }

		friend bool operator==(const world_view_iterator<Archetype, T...>& lhs, const world_view_iterator<Archetype, T...>& rhs) {
			return lhs.m_archetype == rhs.m_archetype;
		}

		friend auto operator<=>(const world_view_iterator& lhs, const world_view_iterator& rhs) { return lhs.m_archetype <=> rhs.m_archetype; }

	private:
		const query_archetype_cache<std::remove_cvref_t<T>...>* m_archetype = nullptr;
		Archetype* m_archetypes = nullptr;
	};

	template<typename Archetype, typename... T>
	class world_view : public std::ranges::view_interface<world_view<T...>> {
	public:
		using element_type = archetype_view<T...>;
		using value_type = archetype_view<T...>;
		using size_type = size_t;
		using difference_type = ptrdiff_t;
		using iterator = world_view_iterator<Archetype, T...>;

		world_view() = default;
		world_view(std::span<const query_archetype_cache<std::remove_cvref_t<T>...>> query_cache, std::span<Archetype> archetypes) :
		    m_query_cache(query_cache), m_archetypes(archetypes) {}

		iterator begin() const { return world_view_iterator<Archetype, T...>(m_query_cache.data(), m_archetypes.data()); }
		iterator end() const { return world_view_iterator<Archetype, T...>(m_query_cache.data() + m_query_cache.size(), nullptr); }

	private:
		std::span<const query_archetype_cache<std::remove_cvref_t<T>...>> m_query_cache;
		std::span<Archetype> m_archetypes;
	};

} // namespace tinyecs
