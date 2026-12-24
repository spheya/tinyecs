#pragma once

#include <atomic>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "entity.hpp"

namespace tinyecs {

	// Todo: Handle type ids across different dynamic libraries

	using type_index = uint32_t;
	constexpr uint32_t entity_type_index = std::numeric_limits<type_index>::max();

	[[nodiscard]] inline type_index next_component_id() noexcept {
		static std::atomic<type_index> next_id = 0;
		return next_id.fetch_add(1);
	}

	[[nodiscard]] inline type_index next_query_id() noexcept {
		static std::atomic<type_index> next_id = 0;
		return next_id.fetch_add(1);
	}

	template<typename T>
	[[nodiscard]] inline type_index component_id() noexcept {
		if constexpr(std::is_same_v<T, entity>) {
			return entity_type_index;
		} else {
			static const type_index id = next_component_id();
			return id;
		}
	}

	template<typename T>
	[[nodiscard]] inline type_index query_id() noexcept {
		static const type_index id = next_query_id();
		return id;
	}

} // namespace tinyecs
