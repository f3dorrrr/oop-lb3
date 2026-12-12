#include "ConsoleLauncher.h"

#include "ConsoleApp.h"
#include "ConsoleVisualizer.h"
#include "FilePalette.h"
#include "StandardPalette.h"

#include <iostream>
#include <string_view>
#include <utility>

ConsoleLauncher::ConsoleLauncher(int argument_count, char* const arguments[]) noexcept
	: argument_count_(argument_count), arguments_(arguments) {}

int ConsoleLauncher::run() const {
	try {
		const auto data_directory = std::filesystem::absolute(arguments_[0]).parent_path() / "data";
		const bool standard_view = argument_count_ > 1 && std::string_view(arguments_[1]) == "--standard-view";
		const int first_path = standard_view ? 2 : 1;
		ConsoleApp app(pathArgument(first_path, data_directory / "levels.txt"),
		               pathArgument(first_path + 1, data_directory / "controls.txt"));
		if (standard_view) {
			ConsoleVisualizer<StandardPalette> visualizer;
			app.run(visualizer);
		} else {
			FilePalette palette(pathArgument(first_path + 2, data_directory / "visualization.txt"));
			if (!palette.configError().empty())
				std::cout << "Используется стандартное оформление. " << palette.configError() << '\n';
			ConsoleVisualizer<FilePalette> visualizer(std::move(palette));
			app.run(visualizer);
		}
		return 0;
	} catch (const std::exception& error) {
		std::cerr << "Ошибка запуска. " << error.what() << '\n';
		return 1;
	}
}

std::filesystem::path ConsoleLauncher::pathArgument(int index, std::filesystem::path fallback) const {
	if (index < argument_count_) return std::filesystem::path(arguments_[index]);
	return fallback;
}
