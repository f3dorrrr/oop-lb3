#include "Robot.h"
#include "Ability/Heal.h"

#include "Status/Shield.h"

Heal::Heal(int heal_amount, int energy_cost, int level)
	: IAbility(energy_cost, level), heal_amount_(positiveParameter(heal_amount)) {}

std::string Heal::getName() const {
	return "Лечение";
}

AbilityResult Heal::use(Robot& robot, GameField&, std::optional<AbilityOffset>) {
	if (!robot.spendEnergy(getEnergyCost())) {
		return AbilityResult::NotEnoughEnergy;
	}

	int overflow = heal_amount_ - (robot.getMaxHealth() - robot.getCurrentHealth());

	robot.heal(heal_amount_);

	if (overflow > 0) {
		robot.addStatus(std::make_unique<Shield>(overflow));
	}

	return AbilityResult::Applied;
}

void Heal::improve() {
	increaseParameter(heal_amount_, 10);
}

std::string Heal::getUpgradeDescription() const {
	return "Увеличение лечения (текущее: " + std::to_string(heal_amount_) + ")";
}
