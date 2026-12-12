#include "FixedLevels.h"
#include "LevelBuilder.h"

#include <fstream>
#include <stdexcept>

FixedLevels::FixedLevels(const std::string& path) {
	std::ifstream input(path);
	if (!input) throw std::runtime_error("Не удалось открыть файл уровней: " + path);

	// Каждый уровень: ширина, высота, ранг врагов, затем строки карты.
	// P — игрок, E — враг, # — стена, ~ — болото, . — пол.
	// L, B, S, O обозначают замедление, горение, щит и перегрузку.
	while (input >> std::ws && input.peek() != std::char_traits<char>::eof()) {
		int width, height, rank;
		const std::string label = "Уровень " + std::to_string(levels_.size() + 1);
		if (!(input >> width >> height >> rank) || width < 1 || width > GameField::max_dimension ||
			height < 1 || height > GameField::max_dimension)
			throw std::runtime_error(label + ": неверные размеры карты или ранг врагов.");

		std::vector<std::string> rows;
		for (int y = 0; y < height; ++y) {
			std::string row;
			if (!(input >> row) || row.size() != static_cast<std::size_t>(width))
				throw std::runtime_error(label + ": некорректная строка карты.");
			rows.push_back(std::move(row));
		}
		try {
			LevelBuilder{}.validate(rows, rank);
		} catch (const std::invalid_argument& error) {
			throw std::runtime_error(label + ": " + error.what());
		}
		levels_.emplace_back(rank, std::move(rows));
	}
	if (input.bad()) throw std::runtime_error("Не удалось прочитать файл уровней: " + path);
	if (levels_.empty()) throw std::runtime_error("Файл уровней пуст: " + path);
}

bool FixedLevels::hasLevel(std::size_t number) const {
	return number > 0 && number <= levels_.size();
}

Level FixedLevels::makeLevel(std::size_t number) const {
	if (!hasLevel(number)) throw std::out_of_range("Уровень отсутствует в файле.");
	const auto& [enemy_rank, rows] = levels_[number - 1];
	return LevelBuilder{}.build(rows, enemy_rank);
}
