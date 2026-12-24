add_subdirectory(graphics EXCLUDE_FROM_ALL SYSTEM)

add_executable(tinyecs_bounce bounce.cpp)
set_property(TARGET tinyecs_bounce PROPERTY CXX_STANDARD 20)
target_compile_definitions(tinyecs_bounce PRIVATE $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
target_link_libraries(tinyecs_bounce PRIVATE tinyecs tinyecs_sample_graphics)

add_executable(tinyecs_boids boids.cpp)
set_property(TARGET tinyecs_boids PROPERTY CXX_STANDARD 20)
target_compile_definitions(tinyecs_boids PRIVATE $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
target_link_libraries(tinyecs_boids PRIVATE tinyecs tinyecs_sample_graphics)
