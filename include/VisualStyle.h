#pragma once

enum class DisplayMode { Normal, Enemies, Walls, Statuses, Count };
enum class VisualEntity { Player, Enemy, Wall, Floor, Swamp, Burn, Shield, Slow, Overload, Count };

struct VisualStyle {
	char symbol;
	int color_code;
};
