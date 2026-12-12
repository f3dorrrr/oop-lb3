#pragma once

#include "EndlessLevels.h"

template<std::size_t Count>
class RandomLevels {
public:
	static_assert(Count > 0, "A campaign must have at least one level");

	bool hasLevel(std::size_t number) const { return number > 0 && number <= Count; }
	Level makeLevel(std::size_t number) { return generator_.makeLevel(number); }

private:
	EndlessLevels generator_;
};
