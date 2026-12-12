#pragma once

#include "Level.h"
#include <random>

class EndlessLevels {
public:
	bool hasLevel(std::size_t number) const { return number > 0; }
	Level makeLevel(std::size_t number);

private:
	std::mt19937 random_{std::random_device{}()};
};
