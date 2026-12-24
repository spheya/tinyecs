#include <cstddef>
#include <functional>
#include <numeric>
#include <ranges>
#include <string>

#include <gtest/gtest.h>
#include <tinyecs/tinyecs.hpp>

#include "components.hpp"
#include "tinyecs/world.hpp"

TEST(world, empty_entity) {
	ecs::world world;
	world.create_entity();
}

TEST(world, single_component) {
	ecs::world world;
	ecs::entity entity = world.create_entity(simple_component<0>{ .x = 67 });
	EXPECT_EQ(world.get<simple_component<0>>(entity).x, 67);
}

TEST(world, multiple_components) {
	ecs::world world;
	ecs::entity entity = world.create_entity(simple_component<0>{ .x = 67 }, simple_component<1>{ .x = 42 });
	EXPECT_EQ(world.get<simple_component<0>>(entity).x, 67);
	EXPECT_EQ(world.get<simple_component<1>>(entity).x, 42);
}

TEST(world, get_multiple_components) {
	ecs::world world;
	ecs::entity entity = world.create_entity(simple_component<0>{ .x = 67 }, simple_component<1>{ .x = 42 });
	auto&& [a, b] = world.get<const simple_component<0>, const simple_component<1>>(entity);
	auto&& [c, d, e] = world.find<simple_component<0>, simple_component<1>, simple_component<2>>(entity);
	EXPECT_EQ(a.x, 67);
	EXPECT_EQ(b.x, 42);
	EXPECT_EQ(c->x, 67);
	EXPECT_EQ(d->x, 42);
	EXPECT_EQ(e, nullptr);
}

TEST(world, const_component) {
	ecs::world world;
	ecs::entity entity = world.create_entity(simple_component<0>{ .x = 67 });
	EXPECT_EQ(world.get<const simple_component<0>>(entity).x, 67);
}

TEST(world, const_world) {
	ecs::world world;
	ecs::entity entity = world.create_entity(simple_component<0>{ .x = 67 });
	const ecs::world& w = world;
	EXPECT_EQ(w.get<simple_component<0>>(entity).x, 67);
}

TEST(world, multi_archetype) {
	ecs::world world;
	ecs::entity entity0 = world.create_entity(simple_component<0>{ .x = 67 });
	ecs::entity entity1 = world.create_entity(simple_component<0>{ .x = 69 }, simple_component<1>{ .x = 314 });
	ecs::entity entity2 = world.create_entity(simple_component<2>{ .x = 42 });
	EXPECT_EQ(world.get<simple_component<0>>(entity0).x, 67);
	EXPECT_EQ(world.get<simple_component<0>>(entity1).x, 69);
	EXPECT_EQ(world.get<simple_component<1>>(entity1).x, 314);
	EXPECT_EQ(world.get<simple_component<2>>(entity2).x, 42);
}

TEST(world, entity_removal) {
	ecs::world world;
	ecs::entity e1 = world.create_entity(simple_component<0>{ .x = 67 });
	ecs::entity e2 = world.create_entity(simple_component<0>{ .x = 42 });
	ecs::entity e3 = world.create_entity(simple_component<0>{ .x = 69 });
	world.remove_entity(e2);
	EXPECT_EQ(world.get<simple_component<0>>(e1).x, 67);
	EXPECT_EQ(world.get<simple_component<0>>(e3).x, 69);
	EXPECT_FALSE(world.contains(e2));
}

TEST(world, remove_last_entity) {
	ecs::world world;
	ecs::entity e = world.create_entity(simple_component<0>{ .x = 67 });
	world.remove_entity(e);
	EXPECT_FALSE(world.contains(e));
}

TEST(world, add_component) {
	ecs::world world;
	ecs::entity e = world.create_entity(simple_component<0>{ .x = 67 });
	world.add_component(e, simple_component<1>{ .x = 42 });
	EXPECT_EQ(world.get<simple_component<0>>(e).x, 67);
	EXPECT_EQ(world.get<simple_component<1>>(e).x, 42);
}

TEST(world, add_component_to_empty) {
	ecs::world world;
	ecs::entity e = world.create_entity();
	world.add_component(e, simple_component<0>{ .x = 42 });
	EXPECT_EQ(world.get<simple_component<0>>(e).x, 42);
}

TEST(world, remove_component) {
	ecs::world world;
	ecs::entity e = world.create_entity(simple_component<0>{}, simple_component<1>{});
	world.remove_component<simple_component<0>>(e);
	EXPECT_EQ(world.find<simple_component<0>>(e), nullptr);
}

TEST(world, remove_last_component) {
	ecs::world world;
	ecs::entity e = world.create_entity(simple_component<0>{});
	world.remove_component<simple_component<0>>(e);
	EXPECT_EQ(world.find<simple_component<0>>(e), nullptr);
}

TEST(world, remove_component_of_entity_in_back) {
	ecs::world world;
	world.create_entity(simple_component<0>{ .x = 42 });
	world.create_entity(simple_component<0>{ .x = 67 });
	world.create_entity(simple_component<0>{ .x = 69 }, simple_component<1>{});
	ecs::entity e = world.create_entity(simple_component<0>{ .x = 314 }, simple_component<1>{});
	world.remove_component<simple_component<1>>(e);
	EXPECT_EQ(world.get<simple_component<0>>(e).x, 314);
	EXPECT_EQ(world.find<simple_component<1>>(e), nullptr);
}

TEST(world, non_trivial_component) {
	size_t copies = 0;
	size_t moves = 0;
	size_t deletions = 0;
	auto create = [&]() {
		non_trivial_component c;
		c.onCopy = [&]() { ++copies; };
		c.onMove = [&]() { ++moves; };
		c.onDestruct = [&]() { ++deletions; };
		return c;
	};

	{
		ecs::world world;
		ecs::entity e = world.create_entity(create());
		world.create_entity(create());
		world.create_entity(create());
		ASSERT_EQ(moves, 3);
		world.remove_entity(e);
		ASSERT_EQ(moves, 4);
		ASSERT_EQ(deletions, 1);
	}
	ASSERT_EQ(copies, 0);
	ASSERT_EQ(deletions, 3);
}

TEST(world, unique_ptr_component) {
	ecs::world world;
	ecs::entity a = world.create_entity(std::make_unique<int>(67));
	ecs::entity b = world.create_entity(std::make_unique<int>(42), std::make_unique<unsigned>(0));
	ecs::entity c = world.create_entity(std::make_unique<int>(5));
	EXPECT_EQ(*world.get<std::unique_ptr<int>>(a), 67);
	EXPECT_EQ(*world.get<std::unique_ptr<int>>(c), 5);
	auto&& [b_int, b_uint] = world.get<std::unique_ptr<int>, std::unique_ptr<unsigned>>(b);
	EXPECT_EQ(*b_int, 42);
	EXPECT_EQ(*b_uint, 0);
}

TEST(world, view) {
	ecs::world world;
	world.create_entity(simple_component<0>{ .x = 1 });
	world.create_entity(simple_component<0>{ .x = 2 });
	world.create_entity(simple_component<0>{ .x = 3 });
	world.create_entity(simple_component<0>{ .x = 4 });
	auto view = ecs::view<const simple_component<0>>(world) | std::views::common;
	int sum = std::accumulate(view.begin(), view.end(), 0, [](int acc, const simple_component<0>& cmp) { return acc + cmp.x; });
	EXPECT_EQ(sum, 10);
}

TEST(world, const_view) {
	ecs::world world;
	world.create_entity(simple_component<0>{ .x = 1 });
	world.create_entity(simple_component<0>{ .x = 2 });
	world.create_entity(simple_component<0>{ .x = 3 });
	world.create_entity(simple_component<0>{ .x = 4 });
	auto view = ecs::const_view<simple_component<0>>(world) | std::views::common;
	int sum = std::accumulate(view.begin(), view.end(), 0, [](int acc, const simple_component<0>& cmp) { return acc + cmp.x; });
	EXPECT_EQ(sum, 10);
}

TEST(world, shared_ptr) {
	ecs::world world;
	std::shared_ptr<int> i = std::make_shared<int>(5);
	EXPECT_EQ(i.use_count(), 1);
	ecs::entity e = world.create_entity(i);
	EXPECT_EQ(i.use_count(), 2);
	world.remove_entity(e);
	EXPECT_EQ(i.use_count(), 1);
}
