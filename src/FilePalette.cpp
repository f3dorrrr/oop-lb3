#include "FilePalette.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {

constexpr std::array<std::string_view, static_cast<std::size_t>(DisplayMode::Count) + 1> modes{
	"NORMAL", "ENEMIES", "WALLS", "STATUSES", "ALL"
};
constexpr std::array<std::string_view, static_cast<std::size_t>(VisualEntity::Count)> entities{
	"PLAYER", "ENEMY", "WALL", "FLOOR", "SWAMP", "BURN", "SHIELD", "SLOW", "OVERLOAD"
};
constexpr std::pair<std::string_view, int> colors[]{
	{"NONE", 0}, {"BLACK", 30}, {"RED", 31}, {"GREEN", 32}, {"YELLOW", 33},
	{"BLUE", 34}, {"MAGENTA", 35}, {"CYAN", 36}, {"WHITE", 37}, {"GRAY", 90},
	{"BRIGHT_RED", 91}, {"BRIGHT_GREEN", 92}, {"BRIGHT_YELLOW", 93}, {"BRIGHT_BLUE", 94},
	{"BRIGHT_MAGENTA", 95}, {"BRIGHT_CYAN", 96}, {"BRIGHT_WHITE", 97}
};

} // namespace

FilePalette::FilePalette(const std::filesystem::path& path) {
	try {
		styles_ = read(path);
	} catch (const std::runtime_error& error) {
		config_error_ = error.what();
	}
}

VisualStyle FilePalette::style(DisplayMode mode, VisualEntity entity) const {
	const auto entity_index = static_cast<std::size_t>(entity);
	const auto& override = styles_.at(static_cast<std::size_t>(mode)).at(entity_index);
	if (override) return *override;
	const auto& common = styles_.back().at(entity_index);
	return common ? *common : defaults_.style(mode, entity);
}

FilePalette::Palette FilePalette::read(const std::filesystem::path& path) const {
	std::ifstream input(path);
	if (!input) throw std::runtime_error("Не удалось открыть " + path.filename().string() + ".");

	Palette result{};
	std::string line;
	std::size_t line_number = 0;
	while (std::getline(input, line)) {
		++line_number;
		const auto start = line.find_first_not_of(" \t\r");
		if (start == std::string::npos || line[start] == '#') continue;

		std::istringstream parser(line);
		std::string mode, entity, symbol, color, extra;
		const auto location = path.filename().string() + ", строка " + std::to_string(line_number) + ". ";
		if (!(parser >> mode >> entity >> symbol >> color) || parser >> extra)
			throw std::runtime_error(location + "Ожидается РЕЖИМ СУЩНОСТЬ СИМВОЛ ЦВЕТ.");

		const auto mode_match = std::find(modes.begin(), modes.end(), mode);
		const auto entity_match = std::find(entities.begin(), entities.end(), entity);
		const auto color_match = std::find_if(std::begin(colors), std::end(colors),
			[&color](const auto& entry) { return entry.first == color; });
		if (mode_match == modes.end() || entity_match == entities.end() || color_match == std::end(colors))
			throw std::runtime_error(location + "Неизвестный режим, сущность или цвет.");
		if (symbol.size() != 1 || symbol[0] < '!' || symbol[0] > '~')
			throw std::runtime_error(location + "Символ должен быть одним печатным символом ASCII без пробела.");
		auto& style = result[mode_match - modes.begin()][entity_match - entities.begin()];
		if (style) throw std::runtime_error(location + "Повторная настройка сущности для этого режима.");
		style = VisualStyle{symbol[0], color_match->second};
	}
	if (input.bad()) throw std::runtime_error("Ошибка чтения " + path.filename().string() + ".");
	return result;
}
