#pragma once

#include "Level.h"
#include <utility>

class FixedLevels {
public:
	explicit FixedLevels(const std::string& path);
	bool hasLevel(std::size_t number) const;
	Level makeLevel(std::size_t number) const;

private:
	std::vector<std::pair<int, std::vector<std::string>>> levels_;
};
