#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

#include "entity.hpp"
#include "meta.hpp"
#include "signature.hpp"
#include "type_id.hpp"

namespace tinyecs {

	template<typename... T>
	struct query_archetype_cache {
		size_t archetype_idx;
		size_t column_indices[sizeof...(T)];
	};

	class query_cache {
	public:
		query_cache() = default;
		query_cache(query_cache&) = delete;
		query_cache& operator=(query_cache&) = delete;
		query_cache(query_cache&& other) noexcept :
		    checked_archetype_count(other.checked_archetype_count), m_data(other.m_data), m_size(other.m_size), m_reserved(other.m_reserved) {
			other.m_data = nullptr;
		}
		query_cache& operator=(query_cache&& other) noexcept {
			if(&other == this) return *this;
			free(m_data);
			checked_archetype_count = other.checked_archetype_count;
			m_data = other.m_data;
			m_size = other.m_size;
			m_reserved = other.m_reserved;
			other.m_data = nullptr;
			return *this;
		}
		~query_cache() { free(m_data); }

		template<typename... T>
		std::span<const query_archetype_cache<T...>> view() const {
			return { static_cast<const query_archetype_cache<T...>*>(m_data), m_size };
		}

		template<typename... T>
		void emplace(const query_archetype_cache<T...>& cache) {
			if(m_size == m_reserved) reserve<T...>(std::max(size_t(4), m_reserved * 2));
			memcpy(static_cast<query_archetype_cache<T...>*>(m_data) + m_size, &cache, sizeof(query_archetype_cache<T...>));
			++m_size;
		}

		template<typename... T>
		void erase(size_t index) {
			if(--m_size == index) return;
			memcpy(
			    static_cast<query_archetype_cache<T...>*>(m_data) + index,
			    static_cast<query_archetype_cache<T...>*>(m_data) + m_size,
			    sizeof(query_archetype_cache<T...>)
			);
		}

		template<typename... T>
		void reserve(size_t count) {
			void* mem;
			if(m_data == nullptr) {
				mem = malloc(count * sizeof(query_archetype_cache<T...>));
			} else {
				mem = realloc(m_data, count * sizeof(query_archetype_cache<T...>));
			}
			if(mem == nullptr) TINYECS_BAD_ALLOC;
			m_reserved = count;
			m_data = mem;
		}

		size_t checked_archetype_count = 0;

	private:
		void* m_data = nullptr;
		size_t m_size = 0;
		size_t m_reserved = 0;
	};

	template<typename T>
	using column = std::conditional_t<std::is_reference_v<T>, std::remove_volatile_t<std::remove_reference_t<T>>, const std::remove_volatile_t<T>>*;

	template<typename T>
	struct query_info;

	template<typename T>
	struct lambda_query_info;

	template<typename T, typename... Components>
	struct query_info<T (*)(Components...)> {
		using columns = std::tuple<column<Components>...>;
		using signature = std::tuple<std::remove_cv_t<Components>...>;
	};

	template<typename T, typename C, typename... Components>
	struct query_info<T (C::*)(Components...)> {
		using columns = std::tuple<C*, column<Components>...>;
		using signature = std::tuple<C, std::remove_cv_t<Components>...>;
	};

	template<typename T, typename C, typename... Components>
	struct query_info<T (C::*)(Components...) const> {
		using columns = std::tuple<const C*, column<Components>...>;
		using signature = std::tuple<C, std::remove_cv_t<Components>...>;
	};

	template<typename T, typename... Components>
	struct query_info<T(Components...)> {
		using columns = std::tuple<column<Components>...>;
		using signature = std::tuple<std::remove_cv_t<Components>...>;
	};

	template<typename T, typename C, typename... Components>
	struct lambda_query_info<T (C::*)(Components...)> {
		using columns = std::tuple<column<Components>...>;
		using signature = std::tuple<std::remove_cv_t<Components>...>;
	};

	template<typename T, typename C, typename... Components>
	struct lambda_query_info<T (C::*)(Components...) const> {
		using columns = std::tuple<column<Components>...>;
		using signature = std::tuple<std::remove_cv_t<Components>...>;
	};

	template<typename T>
	struct query_info : public lambda_query_info<decltype(&std::remove_cvref_t<T>::operator())> {};

	template<size_t I, typename... T>
	struct first_component_in_query;

	template<size_t I>
	struct first_component_in_query<I> {
		constexpr static size_t idx = std::numeric_limits<size_t>::max();
	};

	template<size_t I, typename First, typename... T>
	struct first_component_in_query<I, First, T...> {
		constexpr static size_t idx = std::is_same_v<std::remove_const_t<First>, entity> ? first_component_in_query<I + 1, T...>::idx : I;
	};

	template<typename... T>
	constexpr size_t first_component_in_query_idx = first_component_in_query<0, T...>::idx;

	template<typename... T>
	constexpr bool has_component_in_query = first_component_in_query_idx<T...> != std::numeric_limits<size_t>::max();

	template<typename... T>
	struct with {
	public:
		with() : m_id{ component_id<T>()... } {}
		bool operator()(const signature& signature) const {
			return [&]<size_t... I>(std::index_sequence<I...>) {
				return ((std::ranges::find(signature.components(), m_id[I]) != signature.components().end()) && ...);
			}(std::make_index_sequence<sizeof...(T)>());
		}

	private:
		type_index m_id[sizeof...(T)];
	};

	template<typename... T>
	struct without {
	public:
		without() : m_id{ component_id<T>()... } {}
		bool operator()(const signature& signature) const {
			return [&]<size_t... I>(std::index_sequence<I...>) {
				return ((std::ranges::find(signature.components(), m_id[I]) == signature.components().end()) && ...);
			}(std::make_index_sequence<sizeof...(T)>());
		}

	private:
		type_index m_id[sizeof...(T)];
	};

	template<typename... T>
	struct all {
	public:
		bool operator()(const signature& signature) const {
			return std::apply([&](auto&&... op) { return (op(signature) && ...); }, m_operands);
		}

	private:
		std::tuple<T...> m_operands;
	};

	template<typename... T>
	struct any {
	public:
		bool operator()(const signature& signature) const {
			return std::apply([&](auto&&... op) { return (op(signature) || ...); }, m_operands);
		}

	private:
		std::tuple<T...> m_operands;
	};

	template<typename... T>
	struct none {
	public:
		bool operator()(const signature& signature) const {
			return std::apply([&](auto&&... op) { return (!op(signature) && ...); }, m_operands);
		}

	private:
		std::tuple<T...> m_operands;
	};

	template<typename... T>
	struct one {
	public:
		bool operator()(const signature& signature) const {
			return std::apply([&](auto&&... op) { return (int(op(signature)) + ...) == 1; }, m_operands);
		}

	private:
		std::tuple<T...> m_operands;
	};

} // namespace tinyecs
