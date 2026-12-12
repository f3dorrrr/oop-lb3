#include "EndlessLevels.h"
#include "LevelBuilder.h"

#include <algorithm>
#include <stdexcept>

Level EndlessLevels::makeLevel(std::size_t number) {
	if (!hasLevel(number)) throw std::out_of_range("Нумерация уровней начинается с 1.");

	constexpr int size = 14;
	constexpr int enemy_count = 7;
	std::vector<std::string> rows(size, std::string(size, '.'));
	std::vector<std::pair<int, int>> wall_candidates;
	for (int y = 1; y < size; y += 2) {
		for (int x = 1; x < size; x += 2) wall_candidates.emplace_back(x, y);
	}
	std::shuffle(wall_candidates.begin(), wall_candidates.end(), random_);
	// Чётные строки и столбцы образуют связанную сеть проходов.
	constexpr int wall_count = 30;
	for (int index = 0; index < wall_count; ++index) {
		const auto [x, y] = wall_candidates[index];
		rows[y][x] = '#';
	}

	std::vector<std::pair<int, int>> available;
	for (int y = 0; y < size; ++y) {
		for (int x = 0; x < size; ++x) {
			if (rows[y][x] == '.') available.emplace_back(x, y);
		}
	}

	std::shuffle(available.begin(), available.end(), random_);
	const auto [start_x, start_y] = available.front();
	rows[start_y][start_x] = 'P';
	for (int index = 1; index <= enemy_count; ++index) {
		const auto [x, y] = available[index];
		rows[y][x] = 'E';
	}

	const std::size_t first_status = enemy_count + 1;
	const auto capacity = available.size() - first_status;
	// Число клеток растёт до заполнения поля, ранг продолжает расти.
	const std::size_t status_count = std::min(capacity, std::min(number, capacity) + 3);
	std::uniform_int_distribution<int> status_index(0, 3);
	for (std::size_t index = 0; index < status_count; ++index) {
		const auto [x, y] = available[first_status + index];
		rows[y][x] = LevelBuilder::status_tiles[status_index(random_)];
	}

	const int rank = static_cast<int>(std::min(number, static_cast<std::size_t>(LevelBuilder::max_enemy_rank)));
	return LevelBuilder{}.build(rows, rank, &random_);
}
