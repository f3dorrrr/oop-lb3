#include "LevelBuilder.h"

#include "Ability/Heal.h"
#include "Ability/Teleport.h"
#include <algorithm>
#include <stdexcept>

std::unique_ptr<IStatus> LevelBuilder::makeStatus(char tile) const {
	switch (tile) {
		case 'L': return IStatus::createDefault(StatusType::Slow);
		case 'B': return IStatus::createDefault(StatusType::Burn);
		case 'S': return IStatus::createDefault(StatusType::Shield);
		case 'O': return IStatus::createDefault(StatusType::Overload);
		default: return nullptr;
	}
}

void LevelBuilder::validate(const std::vector<std::string>& rows, int rank) const {
	if (rows.empty() || rows.front().empty() || rows.size() > GameField::max_dimension ||
		rows.front().size() > GameField::max_dimension || rank < 1 || rank > max_enemy_rank)
		throw std::invalid_argument("Некорректное описание уровня.");
	int player_count = 0;
	int enemy_count = 0;
	for (const auto& row : rows) {
		if (row.size() != rows.front().size() || row.find_first_not_of(".#~PELBSO") != std::string::npos)
			throw std::invalid_argument("Некорректная строка карты.");
		player_count += std::count(row.begin(), row.end(), 'P');
		enemy_count += std::count(row.begin(), row.end(), 'E');
	}
	if (player_count != 1 || enemy_count == 0)
		throw std::invalid_argument("На уровне нужен один игрок и хотя бы один враг.");
}

Level LevelBuilder::build(const std::vector<std::string>& rows, int rank, std::mt19937* random) const {
	validate(rows, rank);
	const int height = static_cast<int>(rows.size());
	const int width = static_cast<int>(rows.front().size());
	std::vector<std::vector<float>> terrain(height, std::vector<float>(width, 1));
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			if (rows[y][x] == '#') terrain[y][x] = 0;
			if (rows[y][x] == '~') terrain[y][x] = 2;
		}
	}

	Level level{std::make_unique<GameField>(width, height, terrain), 0, 0};
	int enemy_index = 0;
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const char tile = rows[y][x];
			if (tile == 'P') {
				level.start_x = x;
				level.start_y = y;
			} else if (tile == 'E') {
				auto enemy = std::make_unique<Robot>(enemy_health, 8, 40, 1, 80, Team::ENEMY, rank);
				const bool heal = random
					? std::bernoulli_distribution(0.5)(*random)
					: enemy_index % 2 == 0;
				if (heal) enemy->addAbility(std::make_unique<Heal>(20, 15));
				else enemy->addAbility(std::make_unique<Teleport>(5, 20));
				if (!level.field->addEnemy(std::move(enemy), x, y))
					throw std::logic_error("Не удалось разместить врага.");
				++enemy_index;
			} else if (auto status = makeStatus(tile)) {
				level.field->addCellStatus(x, y, std::move(status));
				if (random && std::bernoulli_distribution(0.15)(*random)) {
					const int index = std::uniform_int_distribution<int>(0, 3)(*random);
					level.field->addCellStatus(x, y, makeStatus(status_tiles[index]));
				}
			}
		}
	}
	return level;
}
