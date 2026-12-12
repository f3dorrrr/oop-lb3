#pragma once
#include <string>

class GameField;
class Robot;
enum class AbilityResult;

class IVisualizer {
public:
	virtual ~IVisualizer() = default;
	virtual void render(const GameField* field, const Robot* player) = 0;
	virtual void renderStats(const Robot* player) = 0;
	virtual void renderAbilityResult(AbilityResult result) const = 0;
	virtual void resetDisplayMode() = 0;
	virtual void cycleDisplayMode() = 0;
	virtual std::string getDisplayModeName() const = 0;
};
