#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <ranges>
#include <span>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "archetype.hpp"
#include "archetype_view.hpp"
#include "entity.hpp"
#include "pack.hpp"
#include "query.hpp"
#include "signature.hpp"
#include "small_vector.hpp"
#include "type_id.hpp"
#include "world_view.hpp"

namespace tinyecs {

	template<typename... T>
	using view = std::ranges::join_view<world_view<archetype, T...>>;

	template<typename... T>
	using const_view = std::ranges::join_view<world_view<const archetype, const T...>>;

	class world {
	public:
		template<typename... T>
		entity create_entity(T&&... components);

		bool remove_entity(entity entity);

		[[nodiscard]] bool contains(entity entity) const;

		template<typename... T>
		[[nodiscard]] pack_t<T&...> get(entity entity);

		template<typename... T>
		[[nodiscard]] pack_t<const T&...> get(entity entity) const;

		template<typename... T>
		[[nodiscard]] pack_t<T*...> find(entity entity);

		template<typename... T>
		[[nodiscard]] pack_t<const T*...> find(entity entity) const;

		template<typename... T>
		void add_component(entity entity, T&&... components);

		template<typename... T>
		void remove_component(entity entity);

		template<typename... Require, typename Func>
		void each(Func&& func);

		template<typename... Require, typename Func>
		void each(Func&& func) const;

		template<typename... T>
		size_t count() const;

		template<typename... T>
		operator view<T...>();

		template<typename... T>
		operator const_view<T...>() const;

	private:
		template<typename... T, typename... Require>
		std::span<const query_archetype_cache<T...>> update_cache(all<Require...> requirements) const;

		template<typename... T>
		void move_entity(entity entity, entity_record& record, size_t src_idx, signature dst, T&&... new_components);

		template<typename... T>
		[[nodiscard]] size_t get_or_create_archetype(signature signature, size_t base = std::numeric_limits<size_t>::max());

		entity m_next_entity = null_entity + 1;
		std::unordered_map<entity, entity_record> m_entities;
		std::unordered_map<signature, size_t> m_archetype_table;
		std::vector<small_vector<size_t, 4>> m_component_archetype_lut;
		mutable std::vector<query_cache> m_query_caches;
		std::vector<archetype> m_archetypes;
	};

	template<typename... T>
	inline entity world::create_entity(T&&... components) {
		size_t archetype_idx = get_or_create_archetype<std::remove_cvref_t<T>...>(create_signature<std::remove_cvref_t<T>...>());
		entity entity = m_next_entity++;
		entity_record record = { .archetype = archetype_idx,
			                     .row = m_archetypes[archetype_idx].create_entity(entity, std::forward<T>(components)...) };
		m_entities.emplace(entity, record);
		return entity;
	}

	inline bool world::remove_entity(entity entity) {
		auto it = m_entities.find(entity);
		if(it == m_entities.end()) return false;
		const entity_record& record = it->second;
		tinyecs::entity new_occupant = m_archetypes[record.archetype].remove_entity(record.row);
		if(new_occupant != null_entity) m_entities.find(new_occupant)->second.row = record.row;
		m_entities.erase(it);
		return true;
	}

	inline bool world::contains(entity entity) const {
		return m_entities.contains(entity);
	}

	template<typename... T>
	inline pack_t<T&...> world::get(entity entity) {
		auto it = m_entities.find(entity);
		assert(it != m_entities.end());
		const entity_record& record = it->second;
		return forward_pack(m_archetypes[record.archetype].get_column<T>()[record.row]...);
	}

	template<typename... T>
	inline pack_t<const T&...> world::get(entity entity) const {
		auto it = m_entities.find(entity);
		assert(it != m_entities.end());
		const entity_record& record = it->second;
		return forward_pack(m_archetypes[record.archetype].get_column<T>()[record.row]...);
	}

	template<typename... T>
	inline pack_t<T*...> world::find(entity entity) {
		auto it = m_entities.find(entity);
		if(it == m_entities.end()) return {};
		archetype& archetype = m_archetypes[it->second.archetype];
		std::tuple<T*...> columns(archetype.try_get_column<T>()...);
		return pack_t<T*...>((std::get<T*>(columns) ? (std::get<T*>(columns) + it->second.row) : nullptr)...);
	}

	template<typename... T>
	inline pack_t<const T*...> world::find(entity entity) const {
		auto it = m_entities.find(entity);
		if(it == m_entities.end()) return {};
		const archetype& archetype = m_archetypes[it->second.archetype];
		std::tuple<const T*...> columns(archetype.try_get_column<T>()...);
		return pack_t<const T*...>((std::get<const T*>(columns) ? (std::get<const T*>(columns) + it->second.row) : nullptr)...);
	}

	template<typename... T>
	inline void world::add_component(entity entity, T&&... components) {
		auto it = m_entities.find(entity);
		assert(it != m_entities.end());
		entity_record& record = it->second;
		const archetype& src_archetype = m_archetypes[record.archetype];
		move_entity(
		    entity,
		    record,
		    record.archetype,
		    extend_signature<std::remove_cvref_t<T>...>(src_archetype.get_signature()),
		    std::forward<T>(components)...
		);
	}

	template<typename... T>
	inline void world::remove_component(entity entity) {
		auto it = m_entities.find(entity);
		assert(it != m_entities.end());
		entity_record& record = it->second;
		const archetype& src_archetype = m_archetypes[record.archetype];
		move_entity(entity, record, record.archetype, reduce_signature<T...>(src_archetype.get_signature()));
	}

	template<typename... Require, typename Func>
	inline void world::each(Func&& func) {
		const all<Require...> requirements{};
		std::apply(
		    [&, f = std::forward<Func>(func)]<typename... T>(T*... columns) {
			    if constexpr(has_component_in_query<T...>) {
				    [&]<size_t... I>(std::index_sequence<I...>) {
					    for(const auto& archetype_cache : update_cache<std::remove_cvref_t<T>...>(requirements)) {
						    archetype& archetype = m_archetypes[archetype_cache.archetype_idx];
						    const size_t size = archetype.size();
						    if(size == 0) return;
						    ((columns = archetype.column<T>(archetype_cache.column_indices[I])), ...);
						    for(size_t i = 0; i < size; ++i) std::invoke(f, columns[i]...);
					    }
				    }(std::make_index_sequence<sizeof...(T)>());
			    } else {
				    for(archetype& archetype : m_archetypes) {
					    const size_t size = archetype.size();
					    if(size == 0) return;
					    if(!requirements(archetype.get_signature())) return;
					    ((columns = archetype.get_column<T>()), ...);
					    for(size_t i = 0; i < size; ++i) std::invoke(f, columns[i]...);
				    }
			    }
		    },
		    typename query_info<Func>::columns{}
		);
	}

	template<typename... Require, typename Func>
	inline void world::each(Func&& func) const {
		const all<Require...> requirements{};
		std::apply(
		    [&, f = std::forward<Func>(func)]<typename... T>(T*... columns) {
			    if constexpr(has_component_in_query<T...>) {
				    [&]<size_t... I>(std::index_sequence<I...>) {
					    for(const auto& archetype_cache : update_cache<std::remove_cvref_t<T>...>(requirements)) {
						    const archetype& archetype = m_archetypes[archetype_cache.archetype_idx];
						    const size_t size = archetype.size();
						    if(size == 0) return;
						    ((columns = archetype.column<T>(archetype_cache.column_indices[I])), ...);
						    for(size_t i = 0; i < size; ++i) std::invoke(f, columns[i]...);
					    }
				    }(std::make_index_sequence<sizeof...(T)>());
			    } else {
				    for(const archetype& archetype : m_archetypes) {
					    const size_t size = archetype.size();
					    if(size == 0) return;
					    if(!requirements(archetype.get_signature())) return;
					    ((columns = archetype.get_column<T>()), ...);
					    for(size_t i = 0; i < size; ++i) std::invoke(f, columns[i]...);
				    }
			    }
		    },
		    typename query_info<Func>::columns{}
		);
	}

	template<typename... T>
	inline size_t world::count() const {
		if constexpr(has_component_in_query<T...>) {
			size_t n = 0;
			for(const auto& archetype_cache : update_cache<std::remove_cvref_t<T>...>(all<>{}))
				n += m_archetypes[archetype_cache.archetype_idx].size();
			return n;
		} else {
			return m_entities.size();
		}
	}

	template<typename... T, typename... Require>
	std::span<const query_archetype_cache<T...>> world::update_cache(all<Require...> requirements) const {
		return [&]<size_t... I>(std::index_sequence<I...>) -> std::span<const query_archetype_cache<T...>> {
			const type_index type_indices[] = { component_id<T>()... };
			const type_index first_component_type = type_indices[first_component_in_query_idx<T...>];
			if(first_component_type >= m_component_archetype_lut.size()) return {};

			const auto& archetypes = m_component_archetype_lut[first_component_type];
			type_index id = query_id<std::tuple<all<Require...>, T...>>();
			if(id >= m_query_caches.size()) m_query_caches.resize(id + 1);
			query_cache& cache = m_query_caches[id];

			if(cache.checked_archetype_count != archetypes.size()) {
				uint64_t quickmask = create_quickmask(type_indices);
				for(size_t i = cache.checked_archetype_count; i < archetypes.size(); ++i) {
					size_t archetype_idx = archetypes[i];
					const archetype& archetype = m_archetypes[archetype_idx];
					if((archetype.get_signature().quickmask() & quickmask) != quickmask) continue;
					if(!requirements(archetype.get_signature())) continue;
					if(quickmask & (uint64_t(1) << 63)) // if the highest bit of the quickmask is set, we need to compare the entire bitmask
						if(!(archetype.get_signature().contains(type_indices[I]) && ...)) continue;
					cache.emplace(
					    query_archetype_cache<T...>{ .archetype_idx = archetype_idx,
					                                 .column_indices = { archetype.column_idx<T>(type_indices[I])... } }
					);
				}
				cache.checked_archetype_count = archetypes.size();
			}
			return cache.view<T...>();
		}(std::make_index_sequence<sizeof...(T)>());
	}

	template<typename... T>
	inline void world::move_entity(entity entity, entity_record& record, size_t src_idx, signature dst, T&&... new_components) {
		size_t dst_archetype_idx = get_or_create_archetype<std::remove_cvref_t<T>...>(std::move(dst), src_idx);
		archetype& dst_archetype = m_archetypes[dst_archetype_idx];
		size_t row = dst_archetype.create_entity(entity, std::forward<T>(new_components)...);
		tinyecs::entity new_occupant = m_archetypes[src_idx].move_entity(dst_archetype, row, record.row);
		if(new_occupant != null_entity) m_entities.find(new_occupant)->second.row = record.row;
		record.archetype = dst_archetype_idx;
		record.row = row;
	}

	template<typename... T>
	inline size_t world::get_or_create_archetype(signature signature, size_t base) {
		auto it = m_archetype_table.try_emplace(signature, m_archetypes.size());
		if(it.second) {
			for(type_index component : signature.components()) {
				if(component >= m_component_archetype_lut.size()) m_component_archetype_lut.resize(component + 1);
				m_component_archetype_lut[component].push_back(m_archetypes.size());
			}
			auto& archetype = m_archetypes.emplace_back(std::move(signature));
			archetype.init<T...>(base == std::numeric_limits<size_t>::max() ? nullptr : &m_archetypes[base]);
			return m_archetypes.size() - 1;
		}
		return it.first->second;
	}

	template<typename... T>
	world::operator view<T...>() {
		return world_view<archetype, T...>(update_cache<std::remove_cvref_t<T>...>({}), m_archetypes) | std::ranges::views::join;
	}

	template<typename... T>
	world::operator const_view<T...>() const {
		return world_view<const archetype, const T...>(update_cache<std::remove_cvref_t<T>...>({}), m_archetypes) | std::ranges::views::join;
	}

} // namespace tinyecs
