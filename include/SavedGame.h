#pragma once

#include "GameField.h"

enum class GameMode { Fixed = 1, Random = 2, Endless = 3 };

struct SavedGame {
	GameMode mode;
	std::size_t level;
	std::unique_ptr<Robot> player;
	std::unique_ptr<GameField> field;
};
