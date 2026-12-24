#include <cmath>
#include <cstdlib>
#include <numbers>

#include <tinyecs/tinyecs.hpp>

#ifndef TINYECS_BENCHMARK
	#define GLAD_GL_IMPLEMENTATION
#endif
#include <graphics.hpp>

namespace {
	struct Boid {
		float vx;
		float vy;
		float discohesionX;
		float discohesionY;
	};
} // namespace

static float random_float() {
	return float(rand()) / float(RAND_MAX);
}

static float random_float(float min, float max) {
	return random_float() * (max - min) + min;
}

static float getWrappedDelta(float a, float b, float bound) {
	float delta = a - b;
	if(delta > bound * 0.5f) return delta - bound;
	if(delta < -bound * 0.5f) return delta + bound;
	return delta;
}

void boidsSample(size_t entityCount) { // NOLINT
	GraphicsContext graphics("boids");
	ecs::world world;

	constexpr float boundX = 960.0f + 16.0f;
	constexpr float boundY = 640.0f + 16.0f;

	for(size_t i = 0; i < entityCount; ++i) {
		float f = random_float(-0.6f, 0.6f) * std::numbers::pi_v<float>;
		world.create_entity(
		    Transform{ .x = random_float(-960.0f / 2.0f, 960.0f / 2.0f), .y = random_float(-640.0f / 2.0f, 640.0f / 2.0f), .size = 3.0f },
		    Renderer{ .r = 1.0f, .g = 1.0f, .b = 0.0f, .a = 1.0f },
		    Boid{ .vx = 0.0f, .vy = 0.0f, .discohesionX = -std::cos(f), .discohesionY = std::sin(f) }
		);
	}

	while(!graphics.shouldClose()) {
		// Boid logic
		world.each([&](const Transform& transform, Boid& boid) {
			float cohesionX = 0.0f;
			float cohesionY = 0.0f;
			float discohesionX = 0.0f;
			float discohesionY = 0.0f;
			float alignX = 0.0f;
			float alignY = 0.0f;
			float separateX = 0.0f;
			float separateY = 0.0f;
			int neighbourCount = 0;
			int separationCount = 0;

			world.each([&](const Transform& otherTransform, const Boid& otherBoid) {
				float dx = getWrappedDelta(otherTransform.x, transform.x, boundX);
				float dy = getWrappedDelta(otherTransform.y, transform.y, boundY);
				float distanceSq = dx * dx + dy * dy;
				if(distanceSq < 1e-5f || distanceSq > 30.0f * 30.0f) return;
				float distance = std::sqrt(distanceSq);
				++neighbourCount;

				float weight = 1.0f - distance / 30.0f;

				cohesionX += dx * weight;
				cohesionY += dy * weight;
				alignX += otherBoid.vx * weight;
				alignY += otherBoid.vy * weight;

				if(distance < 12.0f) {
					float separationWeight = 1.0f - distance / 12.0f;
					separateX += (-dx / distance) * separationWeight;
					separateY += (-dy / distance) * separationWeight;
					++separationCount;
				}
			});

			if(neighbourCount > 100) {
				float weight = float(neighbourCount - 100) / 100.0f;
				discohesionX = weight * (boid.discohesionX * cohesionX + boid.discohesionY * cohesionY);
				discohesionY = weight * (-boid.discohesionY * cohesionX + boid.discohesionX * cohesionY);
			}

			float cohesionMagnitude = std::sqrt(cohesionX * cohesionX + cohesionY * cohesionY);
			if(cohesionMagnitude > 1e-5f) {
				cohesionX /= cohesionMagnitude;
				cohesionY /= cohesionMagnitude;
			}

			float alignMagnitude = std::sqrt(alignX * alignX + alignY * alignY);
			if(alignMagnitude > 1e-5f) {
				alignX /= alignMagnitude;
				alignY /= alignMagnitude;
			}

			float separationMagnitude = std::sqrt(separateX * separateX + alignY * alignY);
			if(separationMagnitude > 1e-5f) {
				separateX /= separationMagnitude;
				separateY /= separationMagnitude;
			}

			float targetX = cohesionX + alignX + 3.0f * separateX + 0.3f * discohesionX;
			float targetY = cohesionY + alignY + 3.0f * separateY + 0.3f * discohesionY;

			boid.vx = std::lerp(boid.vx, targetX, 0.5f);
			boid.vy = std::lerp(boid.vy, targetY, 0.5f);
			float magnitude = std::sqrt(boid.vx * boid.vx + boid.vy * boid.vy);
			if(magnitude > 1e-5f) {
				boid.vx /= magnitude / 3.0f;
				boid.vy /= magnitude / 3.0f;
			}
		});

		// Update positions based on velocity
		world.each([](Transform& transform, const Boid& velocity) {
			transform.x += velocity.vx;
			transform.y += velocity.vy;
			while(transform.x < -boundX / 2.0f) transform.x += boundX;
			while(transform.x > +boundX / 2.0f) transform.x -= boundX;
			while(transform.y < -boundY / 2.0f) transform.y += boundY;
			while(transform.y > +boundY / 2.0f) transform.y -= boundY;
		});
		graphics.draw(world);
	}
}

#ifndef TINYECS_BENCHMARK
int main() {
	boidsSample(1000);
	return 0;
}
#endif
