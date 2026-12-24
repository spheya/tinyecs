#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <type_traits>
#include <utility>

#include "component.hpp"
#include "entity.hpp"
#include "meta.hpp"
#include "signature.hpp"
#include "small_vector.hpp"
#include "type_id.hpp"

namespace tinyecs {

	class archetype {
	public:
		explicit archetype(signature signature) noexcept : m_signature(std::move(signature)) {}
		archetype(archetype&) = delete;
		archetype& operator=(archetype&) = delete;
		archetype(archetype&& other) noexcept;
		archetype& operator=(archetype&& other) noexcept;
		~archetype();

		template<typename... T>
		void init(const archetype* base = nullptr);

		template<typename... T>
		[[nodiscard]] size_t create_entity(entity entity, T&&... components);
		entity remove_entity(size_t row);
		entity move_entity(archetype& dst, size_t dst_row, size_t src_row);

		template<typename T>
		[[nodiscard]] size_t column_idx(type_index type) const;
		template<typename T>
		[[nodiscard]] T* column(size_t idx);
		template<typename T>
		[[nodiscard]] const T* column(size_t idx) const;

		template<typename T>
		[[nodiscard]] const T* try_get_column() const;
		template<typename T>
		[[nodiscard]] const T* try_get_column(type_index type) const;
		template<typename T>
		[[nodiscard]] T* try_get_column();
		template<typename T>
		[[nodiscard]] T* try_get_column(type_index type);
		template<typename T>
		[[nodiscard]] const T* get_column() const;
		template<typename T>
		[[nodiscard]] const T* get_column(type_index type) const;
		template<typename T>
		[[nodiscard]] T* get_column();
		template<typename T>
		[[nodiscard]] T* get_column(type_index type);

		void reserve(size_t capacity);
		[[nodiscard]] size_t size() const noexcept { return m_size; }
		[[nodiscard]] size_t capacity() const noexcept { return m_capacity; }
		[[nodiscard]] const signature& get_signature() const noexcept { return m_signature; }

	private:
		constexpr static size_t initial_capacity = 8;

		void allocate_columns();

		signature m_signature;
		size_t m_size = 0;
		size_t m_capacity = 0;
		small_vector<component_info, 4> m_component_info;
		small_vector<void*, 4> m_columns;
		entity* m_entities = nullptr;
	};

	inline archetype::archetype(archetype&& other) noexcept :
	    m_signature(std::move(other.m_signature)),
	    m_size(other.m_size),
	    m_capacity(other.m_capacity),
	    m_component_info(std::move(other.m_component_info)),
	    m_columns(std::move(other.m_columns)),
	    m_entities(other.m_entities) {
		other.m_entities = nullptr;
	}

	inline archetype& archetype::operator=(archetype&& other) noexcept {
		if(&other == this) return *this;

		free(m_entities);
		for(void* column : m_columns) free(column);

		m_signature = std::move(other.m_signature);
		m_size = other.m_size;
		m_capacity = other.m_capacity;
		m_component_info = std::move(other.m_component_info);
		m_columns = std::move(other.m_columns);
		m_entities = other.m_entities;
		other.m_entities = nullptr;

		return *this;
	}

	inline archetype::~archetype() {
		if(m_entities) {
			free(m_entities);
			for(size_t i = 0; i < m_columns.size(); ++i) {
				const component_info& info = m_component_info[i];
				if(!info.is_trivially_destructable()) { info.destroy_n(m_columns[i], m_size); }
				if(info.has_trivial_alignment()) {
					free(m_columns[i]);
				} else {
					operator delete(m_columns[i], std::align_val_t{ info.alignment });
				}
			}
		}
	}

	template<typename... T>
	inline void archetype::init(const archetype* base) {
		m_component_info.resize(m_signature.components().size());

		// Copy over any component info from the base
		if(base) {
			for(size_t i = 0; i < m_component_info.size(); ++i) {
				component_info& dst_component = m_component_info[i];
				auto it = std::ranges::find(base->m_signature.components(), m_signature.components()[i]);
				if(it != base->m_signature.components().end()) {
					size_t idx = size_t(it - base->m_signature.components().begin());
					dst_component = base->m_component_info[idx];
				}
			}
		}

		// Initialize component info based on template arguments
		(
		    [&]() {
			    auto it = std::ranges::find(m_signature.components(), component_id<T>());
			    assert(it != m_signature.components().end());
			    size_t idx = size_t(it - m_signature.components().begin());
			    m_component_info[idx] = create_component_info<T>();
		    }(),
		    ...
		);
		allocate_columns();
	}

	template<typename... T>
	inline size_t archetype::create_entity(entity entity, T&&... components) {
		if(m_size == m_capacity) reserve(m_capacity * 2);
		m_entities[m_size] = entity;
		(std::construct_at(get_column<std::remove_cvref_t<T>>() + m_size, std::forward<T>(components)), ...);
		return m_size++;
	}

	inline entity archetype::remove_entity(size_t row) {
		assert(row < m_size);
		--m_size;
		if(row == m_size) {
			// Last entity, remove it
			for(size_t i = 0; i < m_columns.size(); ++i) {
				if(!m_component_info[i].is_trivially_destructable()) {
					const component_info& component = m_component_info[i];
					char* column = static_cast<char*>(m_columns[i]);
					m_component_info[i].destroy(column + m_size * component.size);
				}
			}
			return null_entity;
		}

		// Replace this entity with the one in the back
		for(size_t i = 0; i < m_columns.size(); ++i) {
			const component_info& component = m_component_info[i];
			char* column = static_cast<char*>(m_columns[i]);
			if(component.is_trivially_copyable()) {
				memcpy(column + row * component.size, column + m_size * component.size, component.size);
			} else {
				component.relocate(column + row * component.size, column + m_size * component.size);
			}
		}
		return m_entities[row] = m_entities[m_size];
	}

	inline entity archetype::move_entity(archetype& dst, size_t dst_row, size_t src_row) {
		--m_size;
		if(src_row == m_size) {
			for(size_t i = 0; i < m_columns.size(); ++i) {
				const component_info& component = m_component_info[i];
				char* src_column = static_cast<char*>(m_columns[i]);
				char* dst_column = static_cast<char*>(dst.try_get_column<void>(m_signature.components()[i]));
				if(dst_column) {
					if(component.is_trivially_copyable()) {
						memcpy(dst_column + dst_row * component.size, src_column + src_row * component.size, component.size);
					} else {
						component.relocate(dst_column + dst_row * component.size, src_column + src_row * component.size);
					}
				} else if(!component.is_trivially_destructable()) {
					component.destroy(src_column + src_row * component.size);
				}
			}
			return null_entity;
		}

		for(size_t i = 0; i < m_columns.size(); ++i) {
			const component_info& component = m_component_info[i];
			char* src_column = static_cast<char*>(m_columns[i]);
			char* dst_column = static_cast<char*>(dst.try_get_column<void>(m_signature.components()[i]));
			if(dst_column) {
				if(component.is_trivially_copyable()) {
					memcpy(dst_column + dst_row * component.size, src_column + src_row * component.size, component.size);
				} else {
					component.move(dst_column + dst_row * component.size, src_column + src_row * component.size);
				}
			}
			if(component.is_trivially_copyable()) {
				memcpy(src_column + src_row * component.size, src_column + m_size * component.size, component.size);
			} else {
				component.relocate(src_column + src_row * component.size, src_column + m_size * component.size);
			}
		}
		return m_entities[src_row] = m_entities[m_size];
	}

	template<typename T>
	size_t archetype::column_idx(type_index type) const {
		assert((std::is_same_v<T, void> || type == component_id<T>()));
		if constexpr(std::is_same_v<std::remove_const_t<T>, entity>) {
			return std::numeric_limits<size_t>::max();
		} else {
			auto it = std::ranges::find(m_signature.components(), type);
			assert(it != m_signature.components().end());
			return size_t(it - m_signature.components().begin());
		}
	}

	template<typename T>
	T* archetype::column(size_t idx) {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			assert(m_signature.components()[idx] == component_id<std::remove_const_t<T>>());
			return static_cast<T*>(m_columns[idx]);
		}
	}

	template<typename T>
	const T* archetype::column(size_t idx) const {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			assert(m_signature.components()[idx] == component_id<std::remove_const_t<T>>());
			return static_cast<const T*>(m_columns[idx]);
		}
	}

	template<typename T>
	inline const T* archetype::try_get_column() const {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			return try_get_column<T>(component_id<std::remove_const_t<T>>());
		}
	}

	template<typename T>
	inline const T* archetype::try_get_column(type_index type) const {
		assert((std::is_same_v<T, void> || type == component_id<T>()));
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			auto it = std::ranges::find(m_signature.components(), type);
			if(it == m_signature.components().end()) return nullptr;
			return static_cast<const T*>(m_columns[size_t(it - m_signature.components().begin())]);
		}
	}

	template<typename T>
	inline T* archetype::try_get_column() {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			return try_get_column<T>(component_id<std::remove_const_t<T>>());
		}
	}

	template<typename T>
	inline T* archetype::try_get_column(type_index type) {
		assert((std::is_same_v<T, void> || type == component_id<T>()));
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			auto it = std::ranges::find(m_signature.components(), type);
			if(it == m_signature.components().end()) return nullptr;
			return static_cast<T*>(m_columns[size_t(it - m_signature.components().begin())]);
		}
	}

	template<typename T>
	inline const T* archetype::get_column() const {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			return get_column<T>(component_id<std::remove_const_t<T>>());
		}
	}

	template<typename T>
	inline const T* archetype::get_column(type_index type) const {
		assert((std::is_same_v<T, void> || type == component_id<std::remove_const_t<T>>()));
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			auto it = std::ranges::find(m_signature.components(), type);
			assert(it != m_signature.components().end());
			return static_cast<const T*>(m_columns[size_t(it - m_signature.components().begin())]);
		}
	}

	template<typename T>
	inline T* archetype::get_column() {
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			return get_column<T>(component_id<std::remove_const_t<T>>());
		}
	}

	template<typename T>
	inline T* archetype::get_column(type_index type) {
		assert((std::is_same_v<T, void> || type == component_id<std::remove_const_t<T>>()));
		if constexpr(std::is_same_v<T, const entity>) {
			return m_entities;
		} else {
			auto it = std::ranges::find(m_signature.components(), type);
			assert(it != m_signature.components().end());
			return static_cast<T*>(m_columns[size_t(it - m_signature.components().begin())]);
		}
	}

	inline void archetype::reserve(size_t capacity) {
		assert(capacity > m_capacity);
		m_capacity = capacity;

		auto* new_entities = static_cast<entity*>(realloc(m_entities, capacity * sizeof(entity)));
		if(!new_entities) TINYECS_BAD_ALLOC;
		m_entities = new_entities;

		for(size_t i = 0; i < m_component_info.size(); ++i) {
			const component_info& info = m_component_info[i];

			if(info.is_trivially_copyable()) {
				if(info.has_trivial_alignment()) {
					void* new_component_data = realloc(m_columns[i], capacity * info.size);
					if(!new_component_data) TINYECS_BAD_ALLOC;
					m_columns[i] = new_component_data;
				} else {
					void* new_component_data = operator new(capacity * info.size, std::align_val_t{ info.alignment }, std::nothrow);
					if(!new_component_data) TINYECS_BAD_ALLOC;
					memcpy(new_component_data, m_columns[i], m_size * info.size);
					free(m_columns[i]);
					m_columns[i] = new_component_data;
				}
			} else {
				void* new_component_data = info.has_trivial_alignment() ?
				                               malloc(capacity * info.size) :
				                               operator new(capacity * info.size, std::align_val_t{ info.alignment }, std::nothrow);
				if(!new_component_data) TINYECS_BAD_ALLOC;
				info.relocate_uninitialized_n(new_component_data, m_columns[i], m_size);
				if(info.has_trivial_alignment()) {
					free(m_columns[i]);
				} else {
					operator delete(m_columns[i], std::align_val_t{ info.alignment });
				}
				m_columns[i] = new_component_data;
			}
		}
	}

	inline void archetype::allocate_columns() {
		m_capacity = initial_capacity;
		m_columns.resize(m_component_info.size());
		m_entities = static_cast<entity*>(malloc(m_capacity * sizeof(entity)));
		if(!m_entities) TINYECS_BAD_ALLOC;
		for(size_t i = 0; i < m_columns.size(); ++i) {
			const component_info& component = m_component_info[i];
			m_columns[i] = malloc(m_capacity * component.size);
			if(!m_columns[i]) TINYECS_BAD_ALLOC;
		}
	}

} // namespace tinyecs
