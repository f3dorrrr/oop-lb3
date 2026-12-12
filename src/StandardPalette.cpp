#include "StandardPalette.h"

#include <array>
#include <cstddef>

VisualStyle StandardPalette::style(DisplayMode, VisualEntity entity) const {
	constexpr std::array<VisualStyle, static_cast<std::size_t>(VisualEntity::Count)> styles{{
		{'P', 32}, {'E', 31}, {'#', 90}, {'.', 0}, {'~', 33},
		{'*', 33}, {'S', 36}, {'s', 34}, {'O', 35}
	}};
	return styles.at(static_cast<std::size_t>(entity));
}
