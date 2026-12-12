#include "ConsoleInput.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string_view>

namespace {

struct Binding {
	std::string_view name;
	char default_key;
};

constexpr Binding bindings[] = {
	{"MOVE_UP", 'w'}, {"MOVE_LEFT", 'a'}, {"MOVE_DOWN", 's'}, {"MOVE_RIGHT", 'd'},
	{"END_TURN", '0'}, {"CHANGE_VIEW", 'v'}, {"SAVE_GAME", 'k'}, {"LOAD_GAME", 'l'}, {"MAIN_MENU", 'q'},
	{"ABILITY_1", '1'}, {"ABILITY_2", '2'}, {"ABILITY_3", '3'}, {"ABILITY_4", '4'}
};
static_assert(std::size(bindings) == static_cast<std::size_t>(CommandKind::Count));

} // namespace

char ConsoleInput::normalize(char key) const {
	return static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
}

std::string_view ConsoleInput::trim(std::string_view text) const {
	const auto start = text.find_first_not_of(" \t\r");
	if (start == std::string_view::npos) return {};
	return text.substr(start, text.find_last_not_of(" \t\r") - start + 1);
}

std::string ConsoleInput::readBindings(const std::filesystem::path& path) {
	std::ifstream config(path);
	if (!config) return "Не удалось открыть " + path.filename().string() + ".";

	std::string line;
	std::size_t line_number = 0;
	while (std::getline(config, line)) {
		++line_number;
		auto text = trim(line);
		if (text.empty() || text.front() == '#') continue;
		const auto error = "Строка " + std::to_string(line_number) + ": ";
		const auto separator = text.find('=');
		if (separator == std::string_view::npos) return error + "ожидается КОМАНДА=КЛАВИША.";
		const auto name = trim(text.substr(0, separator));
		const auto key = trim(text.substr(separator + 1));
		const auto binding = std::find_if(std::begin(bindings), std::end(bindings),
			[name](const Binding& item) { return item.name == name; });
		if (binding == std::end(bindings)) return error + "неизвестная команда.";
		if (key.size() != 1 || key[0] < '!' || key[0] > '~')
			return error + "нужен один печатный символ ASCII без пробела.";
		auto& current = keys_[binding - std::begin(bindings)];
		if (current != '\0') return error + "для команды уже задана клавиша.";
		if (std::find(keys_.begin(), keys_.end(), normalize(key[0])) != keys_.end())
			return error + "клавиша уже назначена другой команде.";
		current = normalize(key[0]);
	}

	if (config.bad()) return "Не удалось прочитать файл управления.";
	for (std::size_t i = 0; i < keys_.size(); ++i) {
		if (keys_[i] == '\0') return "Команда " + std::string(bindings[i].name) + " без клавиши.";
	}
	return {};
}

ConsoleInput::ConsoleInput(std::istream& input, const std::filesystem::path& config)
	: input_(input), config_error_(readBindings(config)) {
	if (!config_error_.empty()) {
		for (std::size_t i = 0; i < keys_.size(); ++i) keys_[i] = bindings[i].default_key;
	}
}

std::optional<char> ConsoleInput::readKey() {
	std::string line;
	if (!std::getline(input_, line)) return std::nullopt;
	const auto text = trim(line);
	return text.size() == 1 ? normalize(text[0]) : '\0';
}

std::optional<CommandKind> ConsoleInput::readCommand() {
	const auto character = readKey();
	if (!character) return std::nullopt;
	return commandFor(*character);
}

CommandKind ConsoleInput::commandFor(char character) const {
	const auto binding = std::find(keys_.begin(), keys_.end(), normalize(character));
	if (binding == keys_.end()) return CommandKind::Unknown;
	return static_cast<CommandKind>(binding - keys_.begin());
}

std::optional<AbilityOffset> ConsoleInput::readOffset() {
	std::string line;
	if (!std::getline(input_, line)) return std::nullopt;

	auto text = trim(line);
	if (!text.empty() && text.front() == '(' && text.back() == ')') {
		text.remove_prefix(1);
		text.remove_suffix(1);
	}
	std::istringstream parser{std::string(text)};
	AbilityOffset offset;
	if (!(parser >> offset.x)) return std::nullopt;
	const int separator = parser.peek();
	if (separator != ',' && (separator == std::char_traits<char>::eof() ||
							!std::isspace(static_cast<unsigned char>(separator))))
		return std::nullopt;
	if ((parser >> std::ws).peek() == ',') parser.get();
	if (!(parser >> offset.y)) return std::nullopt;
	if (!(parser >> std::ws).eof()) return std::nullopt;
	return offset;
}

char ConsoleInput::key(CommandKind command) const {
	return static_cast<char>(std::toupper(static_cast<unsigned char>(keys_.at(
		static_cast<std::size_t>(command)))));
}
