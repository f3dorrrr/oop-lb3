#pragma once
#include "AbilityOffset.h"
#include <optional>
#include <string>

class Robot;
class GameField;

enum class AbilityResult {
	Applied, Unavailable, UnknownAbility, Overloaded, NotEnoughEnergy, NoTarget,
	OffsetRequired, OutOfRange, BlockedDestination
};

class IAbility {
public:
	virtual ~IAbility() = default;

	virtual std::string getName() const = 0;
	int getEnergyCost() const { return energy_cost_; }
	virtual AbilityResult use(Robot& robot, GameField& field,
							  std::optional<AbilityOffset> offset = std::nullopt) = 0;
	virtual int targetRange() const { return 0; }

	int getLevel() const { return level_; }
	void upgrade();
	virtual std::string getUpgradeDescription() const = 0;

protected:
	IAbility(int energy_cost, int level);
	static int positiveParameter(int value);
	void increaseParameter(int& value, int amount) const;
	void reduceEnergyCost();

private:
	int energy_cost_;
	int level_;

	virtual void improve() = 0;
};
