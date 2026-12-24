#include <cstdlib>

#include <tinyecs/tinyecs.hpp>

#ifndef TINYECS_BENCHMARK
	#define GLAD_GL_IMPLEMENTATION
#endif
#include <graphics.hpp>

namespace {
	struct Velocity {
		float x;
		float y;
	};
} // namespace

static float random_float() {
	return float(rand()) / float(RAND_MAX);
}

static float random_float(float min, float max) {
	return random_float() * (max - min) + min;
}

void bounceSample(size_t entityCount) { // NOLINT
	GraphicsContext graphics("bounce");
	ecs::world world;

	for(size_t i = 0; i < entityCount; ++i) {
		world.create_entity(
		    Transform{ .x = 0.0f, .y = 0.0f, .size = 8.0f },
		    Renderer{ .r = random_float(), .g = random_float(), .b = random_float(), .a = 1.0f },
		    Velocity{ .x = random_float(-4.0f, 4.0f), .y = random_float(-4.0f, 4.0f) }
		);
	}

	while(!graphics.shouldClose()) {
		world.each([](Transform& transform, Velocity& velocity) {
			transform.x += velocity.x;
			transform.y += velocity.y;
			if(std::abs(transform.x) > 960.0f / 2.0f) velocity.x = -velocity.x;
			if(std::abs(transform.y) > 640.0f / 2.0f) velocity.y = -velocity.y;
		});
		graphics.draw(world);
	}
}

#ifndef TINYECS_BENCHMARK
int main() {
	bounceSample(1000);
	return 0;
}
#endif
