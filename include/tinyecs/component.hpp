#pragma once

#include <bit>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <type_traits>
#include <utility>

#include "meta.hpp"

namespace tinyecs {

	struct component_info {
		size_t size = 0;
		size_t alignment = 0;

		void (*move)(void* dst, void* src) = nullptr;
		void (*relocate)(void* dst, void* src) = nullptr; // same as calling `move(a, b); destroy(b);`
		void (*relocate_uninitialized_n)(void* dst, void* src, size_t n) = nullptr;

		void (*destroy)(void* memory) = nullptr;
		void (*destroy_n)(void* memory, size_t n) = nullptr;

		[[nodiscard]] bool is_trivially_copyable() const noexcept { return move == nullptr; }
		[[nodiscard]] bool is_trivially_destructable() const noexcept { return destroy == nullptr; }
		[[nodiscard]] bool has_trivial_alignment() const noexcept { return alignment <= alignof(std::max_align_t); }
	};

	template<typename T>
	[[nodiscard]] constexpr component_info create_component_info() {
		static_assert(std::has_single_bit(alignof(T)), "Alignment must be a power of 2");
		static_assert(sizeof(T) % alignof(T) == 0, "Size must be a multiple of alignment");
		component_info result{ .size = sizeof(T), .alignment = alignof(T) };

		if constexpr(!std::is_trivially_copyable_v<T>) {
			result.move = +[](void* TINYECS_RESTRICT dst, void* TINYECS_RESTRICT src) { *static_cast<T*>(dst) = std::move(*static_cast<T*>(src)); };
			result.relocate = +[](void* TINYECS_RESTRICT dst, void* TINYECS_RESTRICT src) {
				*static_cast<T*>(dst) = std::move(*static_cast<T*>(src));
				std::destroy_at(static_cast<T*>(src));
			};
			result.relocate_uninitialized_n = +[](void* TINYECS_RESTRICT dst, void* TINYECS_RESTRICT src, size_t n) {
				std::uninitialized_move_n(static_cast<T*>(src), n, static_cast<T*>(dst));
				std::destroy_n(static_cast<T*>(src), n);
			};
		}
		if constexpr(!std::is_trivially_destructible_v<T>) {
			result.destroy = +[](void* memory) { std::destroy_at(static_cast<T*>(memory)); };
			result.destroy_n = +[](void* memory, size_t n) { std::destroy_n(static_cast<T*>(memory), n); };
		}
		return result;
	}

} // namespace tinyecs
