#pragma once

#include <cassert>
#include <cstdlib>
#include <new>

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#if defined(NDEBUG) && (defined(__clang__) || defined(__GNUC__))
	#define TINYECS_ASSUME(x) \
		if(!(x)) __builtin_unreachable()
#elif defined(NDEBUG) && defined(_MSC_VER)
	#define TINYECS_ASSUME(x) __assume(x)
#else
	#define TINYECS_ASSUME(x) assert((x))
#endif

#if (defined(__clang__) || defined(__GNUC__))
	#define TINYECS_RESTRICT __restrict__
#elif defined(_MSC_VER)
	#define TINYECS_RESTRICT __restrict
#else
	#define TINYECS_RESTRICT
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

#ifndef TINYECS_BAD_ALLOC
	#if defined(TINYECS_NO_EXCEPTIONS) || (!defined(__cpp_exceptions) && !defined(_CPPUNWIND))
		#define TINYECS_BAD_ALLOC \
			do {                  \
				assert(false);    \
				std::abort(-1);   \
			} while(0)
	#else
		#define TINYECS_BAD_ALLOC throw std::bad_alloc()
	#endif
#endif
