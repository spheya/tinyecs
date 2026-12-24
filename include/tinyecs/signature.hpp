#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <span>
#include <type_traits>
#include <utility>

#include "entity.hpp"
#include "small_vector.hpp"
#include "type_id.hpp"

namespace tinyecs {

	class signature {
	public:
		signature(std::initializer_list<type_index> components) : signature(small_vector<type_index, 2>(components)) {}
		signature(small_vector<type_index, 2> components) : m_components(std::move(components)), m_quickmask(0) {
			if(!m_components.empty()) {
				std::ranges::sort(m_components);
				m_bitmask.resize(1 + m_components.back() / 64);
				for(type_index idx : m_components) m_bitmask[idx / 64] |= uint64_t(1) << (idx % 64);
				for(uint64_t word : m_bitmask) m_quickmask |= word;
				if(m_bitmask.size() != 1) m_quickmask |= uint64_t(1) << 63; // set the highest bit to flag that the quickmask test is not accurate
			}
		}

		[[nodiscard]] std::span<const type_index> components() const noexcept { return m_components; }
		[[nodiscard]] uint64_t quickmask() const noexcept { return m_quickmask; }

		template<typename T>
		[[nodiscard]] bool contains(type_index idx) const noexcept {
			if constexpr(std::is_same_v<T, entity>) {
				return true;
			} else {
				assert(idx != entity_type_index);
				if(idx / 64 >= m_bitmask.size()) return false;
				return m_bitmask[idx / 64] & (uint64_t(1) << (idx % 64));
			}
		}

		[[nodiscard]] bool contains(type_index idx) const noexcept {
			if(idx == entity_type_index) return true;
			if(idx / 64 >= m_bitmask.size()) return false;
			return m_bitmask[idx / 64] & (uint64_t(1) << (idx % 64));
		}

		bool operator==(const signature& other) const { return m_components == other.m_components; }
		bool operator!=(const signature& other) const { return m_components != other.m_components; }

	private:
		small_vector<type_index, 2> m_components;
		small_vector<uint64_t, 2> m_bitmask;
		uint64_t m_quickmask;
	};

	[[nodiscard]] inline uint64_t create_quickmask(std::span<const type_index> types) {
		uint64_t result = 0;
		for(auto type : types) {
			if(type == entity_type_index) continue;
			if(type > 63) result |= uint64_t(1) << 63; // set the highest bit to flag that the quickmask test is not accurate
			result |= uint64_t(1) << (type % type_index(64));
		}
		return result;
	}

	template<typename... T>
	[[nodiscard]] inline signature create_signature() {
		return { component_id<T>()... };
	}

	template<typename... T>
	[[nodiscard]] inline signature extend_signature(const signature& base) {
		small_vector<type_index, 2> types(base.components().begin(), base.components().size());
		(types.push_back(component_id<T>()), ...);
		return signature(std::move(types));
	}

	template<typename... T>
	[[nodiscard]] inline signature reduce_signature(const signature& base) {
		small_vector<type_index, 2> types(base.components().begin(), base.components().size());
		(types.erase(std::ranges::find(types.begin(), types.end(), component_id<T>())), ...);
		return signature(std::move(types));
	}

	template<typename T>
	[[nodiscard]] inline bool contains(signature& signature) noexcept {
		return std::ranges::find(signature.components(), component_id<T>()) != signature.components().end();
	}

} // namespace tinyecs

template<>
struct std::hash<tinyecs::signature> {
	// from https://stackoverflow.com/a/27216842
	std::size_t operator()(const tinyecs::signature& signature) const noexcept {
		std::size_t hash = signature.components().size();
		for(auto i : signature.components()) hash ^= i + 0x9e3779b9 + (hash << 6) + (hash >> 2);
		return hash;
	}
};
