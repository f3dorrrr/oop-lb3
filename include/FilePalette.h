#pragma once

#include "StandardPalette.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>

class FilePalette {
public:
	explicit FilePalette(const std::filesystem::path& path);
	VisualStyle style(DisplayMode mode, VisualEntity entity) const;
	const std::string& configError() const { return config_error_; }

private:
	using ModeStyles = std::array<std::optional<VisualStyle>, static_cast<std::size_t>(VisualEntity::Count)>;
	using Palette = std::array<ModeStyles, static_cast<std::size_t>(DisplayMode::Count) + 1>;

	Palette styles_{};
	StandardPalette defaults_;
	std::string config_error_;

	Palette read(const std::filesystem::path& path) const;
};
