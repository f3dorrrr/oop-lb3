#pragma once

#include <array>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>

#include "Ability/AbilityOffset.h"

enum class CommandKind {
	Up, Left, Down, Right, EndTurn, View, Save, Load, Menu,
	Ability1, Ability2, Ability3, Ability4, Count, Unknown
};

class ConsoleInput {
public:
	ConsoleInput(std::istream& input, const std::filesystem::path& config);

	std::optional<char> readKey();
	std::optional<CommandKind> readCommand();
	std::optional<AbilityOffset> readOffset();
	char key(CommandKind command) const;
	CommandKind commandFor(char character) const;
	const std::string& configError() const { return config_error_; }

private:
	std::istream& input_;
	std::array<char, static_cast<std::size_t>(CommandKind::Count)> keys_{};
	std::string config_error_;

	char normalize(char key) const;
	std::string_view trim(std::string_view text) const;
	std::string readBindings(const std::filesystem::path& path);
};
