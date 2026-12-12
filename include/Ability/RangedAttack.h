#pragma once
#include "IAbility.h"

class RangedAttack : public IAbility {
private:
	friend class SaveGame;

	int damage_;
	int range_;
	void improve() override;

public:
	RangedAttack(int damage, int range, int energy_cost, int level = 1);

	std::string getName() const override;
	AbilityResult use(Robot& robot, GameField& field,
					  std::optional<AbilityOffset> offset = std::nullopt) override;

	std::string getUpgradeDescription() const override;
};
