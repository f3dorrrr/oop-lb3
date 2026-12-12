#pragma once
#include "IAbility.h"

class Teleport : public IAbility {
private:
	friend class SaveGame;

	int max_distance_;
	void improve() override;

public:
	Teleport(int max_distance, int energy_cost, int level = 1);

	std::string getName() const override;
	AbilityResult use(Robot& robot, GameField& field,
					  std::optional<AbilityOffset> offset = std::nullopt) override;

	int targetRange() const override { return max_distance_; }
	std::string getUpgradeDescription() const override;
};
