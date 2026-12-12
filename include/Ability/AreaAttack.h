#pragma once
#include "IAbility.h"

class AreaAttack : public IAbility {
private:
	friend class SaveGame;

	int damage_;
	int radius_;
	void improve() override;

public:
	AreaAttack(int damage, int radius, int energy_cost, int level = 1);

	std::string getName() const override;
	AbilityResult use(Robot& robot, GameField& field,
					  std::optional<AbilityOffset> offset = std::nullopt) override;

	std::string getUpgradeDescription() const override;
};
