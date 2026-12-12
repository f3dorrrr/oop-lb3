#pragma once
#include "IAbility.h"

class Heal : public IAbility {
private:
	friend class SaveGame;

	int heal_amount_;
	void improve() override;

public:
	Heal(int heal_amount, int energy_cost, int level = 1);

	std::string getName() const override;
	AbilityResult use(Robot& robot, GameField& field,
					  std::optional<AbilityOffset> offset = std::nullopt) override;

	std::string getUpgradeDescription() const override;
};
