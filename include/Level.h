#pragma once

#include "GameField.h"

struct Level {
	std::unique_ptr<GameField> field;
	int start_x;
	int start_y;
};
