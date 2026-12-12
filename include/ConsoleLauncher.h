#pragma once

#include <filesystem>

class ConsoleLauncher {
public:
	ConsoleLauncher(int argument_count, char* const arguments[]) noexcept;
	int run() const;

private:
	int argument_count_;
	char* const* arguments_;

	std::filesystem::path pathArgument(int index, std::filesystem::path fallback) const;
};
