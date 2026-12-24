#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <tinyecs/tinyecs.hpp>

#include "components.hpp"

TEST(iteration, empty) {
	ecs::world world;
	int calls = 0;
	world.each([&](simple_component<0>& /*c*/) { ++calls; });
	EXPECT_EQ(calls, 0);
}

TEST(iteration, simple) {
	ecs::world world;
	int calls = 0;
	world.create_entity(simple_component<0>{}, simple_component<1>{});
	world.create_entity(simple_component<1>{});
	world.create_entity(simple_component<0>{});
	world.each([&](simple_component<0>& /*c*/) { ++calls; });
	EXPECT_EQ(calls, 2);
}

TEST(iteration, multi) {
	ecs::world world;
	int calls = 0;
	world.create_entity(simple_component<0>{}, simple_component<1>{});
	world.create_entity(simple_component<1>{});
	world.create_entity(simple_component<0>{});
	world.each([&](simple_component<0>& /*c*/, simple_component<1>& /* o_c */) { ++calls; });
	EXPECT_EQ(calls, 1);
}

TEST(iteration, member) {
	ecs::world world;
	ecs::entity e1 = world.create_entity(member_function_component{ .x = 1, .y = 2 });
	ecs::entity e2 = world.create_entity(member_function_component{ .x = 6, .y = 7 });
	world.each(&member_function_component::increase);
	EXPECT_EQ(world.get<member_function_component>(e1).x, 2);
	EXPECT_EQ(world.get<member_function_component>(e2).x, 7);
}

TEST(iteration, simple_requirements) {
	ecs::world world;
	int calls = 0;
	world.create_entity(simple_component<0>{}, simple_component<1>{});
	world.create_entity(simple_component<1>{});
	world.create_entity(simple_component<0>{});
	world.each<ecs::with<simple_component<1>>>([&](simple_component<0>& /*c*/) { ++calls; });
	EXPECT_EQ(calls, 1);
}

TEST(iteration, logic_requirements) {
	ecs::world world;
	int calls = 0;
	world.create_entity(simple_component<0>{}, simple_component<1>{});
	world.create_entity(simple_component<1>{}, tag{});
	world.create_entity(simple_component<0>{}, tag{});
	world.each<ecs::any<ecs::with<simple_component<1>>, ecs::with<tag>>>([&](simple_component<0>& /*c*/) { ++calls; });
	EXPECT_EQ(calls, 2);
}

TEST(iteration, entity_access) {
	ecs::world world;
	std::vector<ecs::entity> called;
	ecs::entity a = world.create_entity(simple_component<0>{});
	ecs::entity b = world.create_entity(simple_component<0>{});
	ecs::entity c = world.create_entity();
	world.each([&](simple_component<0>& /*c*/, tinyecs::entity e) { called.push_back(e); });
	EXPECT_TRUE(std::ranges::find(called, a) != called.end());
	EXPECT_TRUE(std::ranges::find(called, b) != called.end());
	EXPECT_TRUE(std::ranges::find(called, c) == called.end());
}

TEST(iteration, entity_first_in_query) {
	ecs::world world;
	std::vector<ecs::entity> called;
	ecs::entity a = world.create_entity(simple_component<0>{});
	ecs::entity b = world.create_entity(simple_component<0>{});
	ecs::entity c = world.create_entity();
	world.each([&](tinyecs::entity e, simple_component<0>& /*c*/) { called.push_back(e); });
	EXPECT_TRUE(std::ranges::find(called, a) != called.end());
	EXPECT_TRUE(std::ranges::find(called, b) != called.end());
	EXPECT_TRUE(std::ranges::find(called, c) == called.end());
}

TEST(iteration, only_query_entity) {
	ecs::world world;
	std::vector<ecs::entity> called;
	ecs::entity a = world.create_entity(simple_component<0>{});
	ecs::entity b = world.create_entity(simple_component<0>{});
	ecs::entity c = world.create_entity();
	world.each([&](tinyecs::entity e) { called.push_back(e); });
	EXPECT_TRUE(std::ranges::find(called, a) != called.end());
	EXPECT_TRUE(std::ranges::find(called, b) != called.end());
	EXPECT_TRUE(std::ranges::find(called, c) != called.end());
}

TEST(iteration, empty_query) {
	ecs::world world;
	int calls = 0;
	world.create_entity(simple_component<0>{});
	world.create_entity(simple_component<0>{});
	world.create_entity();
	world.each([&]() { ++calls; });
	EXPECT_EQ(calls, 3);
}
