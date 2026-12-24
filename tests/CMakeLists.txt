set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GoogleTest)
include(FetchContent)

FetchContent_Declare(
  googletest
  SYSTEM EXCLUDE_FROM_ALL
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.18.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tinyecs_tests world.cpp iteration.cpp)
set_property(TARGET tinyecs_tests PROPERTY CXX_STANDARD 20)
target_compile_definitions(tinyecs_tests PRIVATE $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
target_link_libraries(tinyecs_tests PRIVATE tinyecs GTest::gtest_main)
gtest_discover_tests(tinyecs_tests)

if(MSVC)
	target_compile_options(tinyecs_tests PRIVATE /W4)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	target_compile_options(tinyecs_tests PRIVATE
		-Weverything
		-Wno-c++98-c++11-c++14-c++17-compat
		-Wno-c++98-c++11-c++14-c++17-compat-pedantic
		-Wno-c++98-compat-pedantic
		-Wno-c++11-compat-pedantic
		-Wno-c++14-compat-pedantic
		-Wno-c++17-compat-pedantic
		-Wno-c++20-compat-pedantic
		-Wno-c++98-compat
		-Wno-c++11-compat
		-Wno-c++14-compat
		-Wno-c++17-compat
		-Wno-c++20-compat
		-Wno-c99-compat

		-Wno-unsafe-buffer-usage
		-Wno-unique-object-duplication # this should be removed eventually
        -Wno-global-constructors       # GTest needs this

		-fdiagnostics-show-template-tree
		-fdiagnostics-show-option
		-fdiagnostics-show-category=name
		-fvisibility=hidden
	)
endif()
