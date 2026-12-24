#pragma once

#include "archetype.hpp"      // IWYU pragma: export
#include "archetype_view.hpp" // IWYU pragma: export
#include "component.hpp"      // IWYU pragma: export
#include "entity.hpp"         // IWYU pragma: export
#include "meta.hpp"           // IWYU pragma: export
#include "pack.hpp"           // IWYU pragma: export
#include "query.hpp"          // IWYU pragma: export
#include "signature.hpp"      // IWYU pragma: export
#include "small_vector.hpp"   // IWYU pragma: export
#include "type_id.hpp"        // IWYU pragma: export
#include "world.hpp"          // IWYU pragma: export
#include "world_view.hpp"     // IWYU pragma: export

#ifndef TINYECS_NO_SMALL_NAMESPACE
namespace ecs {
	using namespace tinyecs;
}
#endif
