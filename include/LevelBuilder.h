#pragma once

#include "Level.h"
#include <limits>
#include <random>

class LevelBuilder {
public:
	static constexpr int enemy_health = 80;
	static constexpr int max_enemy_rank = (std::numeric_limits<int>::max() - enemy_health) / Robot::health_per_rank + 1;
	inline static constexpr char status_tiles[] = {'L', 'B', 'S', 'O'};

	void validate(const std::vector<std::string>& rows, int rank) const;
	Level build(const std::vector<std::string>& rows, int rank, std::mt19937* random = nullptr) const;

private:
	std::unique_ptr<IStatus> makeStatus(char tile) const;
};
