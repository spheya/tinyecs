#pragma once

#include <tuple>
#include <utility>

namespace tinyecs {

	template<typename... T>
	struct pack;

	template<typename T>
	struct pack<T> {
		using type = T;
	};

	template<typename First, typename Second, typename... T>
	struct pack<First, Second, T...> {
		using type = std::tuple<First, Second, T...>;
	};

	template<typename... T>
	using pack_t = pack<T...>::type;

	template<typename... T>
	pack_t<T&&...> forward_pack(T&&... args) {
		static_assert(sizeof...(T) > 0, "A pack cannot be empty");
		if constexpr(sizeof...(T) == 1) {
			return std::forward<T...>(args...);
		} else {
			return std::forward_as_tuple(std::forward<T>(args)...);
		}
	}

} // namespace tinyecs
