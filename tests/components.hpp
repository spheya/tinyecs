#include <cstddef>
#include <functional>
#include <utility>

template<size_t I>
struct simple_component {
	int x;
};

struct member_function_component {
	int x;
	int y;
	void increase() { ++x; }
};

struct tag {};

class non_trivial_component {
public:
	non_trivial_component() = default;
	non_trivial_component(const non_trivial_component& other) : onMove(other.onMove), onCopy(other.onCopy), onDestruct(other.onDestruct) {
		if(onCopy) onCopy();
	}
	non_trivial_component& operator=(const non_trivial_component& other) {
		if(onDestruct) onDestruct();
		onMove = other.onMove;
		onCopy = other.onCopy;
		onDestruct = other.onDestruct;
		if(onCopy) onCopy();
		return *this;
	}
	non_trivial_component(non_trivial_component&& other) noexcept :
	    onMove(std::move(other.onMove)), onCopy(std::move(other.onCopy)), onDestruct(std::move(other.onDestruct)) {
		other.onDestruct = nullptr;
		if(onMove) onMove();
	}
	non_trivial_component& operator=(non_trivial_component&& other) noexcept {
		if(onDestruct) onDestruct();
		onMove = std::move(other.onMove);
		onCopy = std::move(other.onCopy);
		onDestruct = std::move(other.onDestruct);
		other.onDestruct = nullptr;
		if(onMove) onMove();
		return *this;
	}
	~non_trivial_component() {
		if(onDestruct) onDestruct();
	}

	std::function<void()> onMove = nullptr;
	std::function<void()> onCopy = nullptr;
	std::function<void()> onDestruct = nullptr;
};
