#pragma once

#include <cstdint>
#include <cstdio>
#include <type_traits>

namespace tinyecs {

	using entity = uint64_t;

	constexpr entity null_entity = {};

	struct entity_record {
		size_t archetype;
		size_t row;
	};

	static_assert(std::is_trivially_copyable_v<entity>);

} // namespace tinyecs
