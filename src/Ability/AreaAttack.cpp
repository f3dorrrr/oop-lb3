#include "Ability/AreaAttack.h"
#include "Robot.h"
#include "GameField.h"
#include <cstdlib>

AreaAttack::AreaAttack(int damage, int radius, int energy_cost, int level)
	: IAbility(energy_cost, level), damage_(positiveParameter(damage)), radius_(positiveParameter(radius)) {}

std::string AreaAttack::getName() const {
	return "Удар вокруг";
}

AbilityResult AreaAttack::use(Robot& robot, GameField& field, std::optional<AbilityOffset>) {
	if (!robot.spendEnergy(getEnergyCost())) {
		return AbilityResult::NotEnoughEnergy;
	}

	int x, y;
	field.getRobotPosition(robot, x, y);

	for (auto* other : field.getRobots()) {
		if (other && other != &robot && other->isAlive() && other->getTeam() != robot.getTeam()) {
			int ox, oy;
			field.getRobotPosition(*other, ox, oy);
			int dist = std::abs(ox - x) + std::abs(oy - y);
			if (dist <= radius_) {
				other->takeDamage(damage_);
				other->addStatus(IStatus::createDefault(StatusType::Overload));
			}
		}
	}

	return AbilityResult::Applied;
}

void AreaAttack::improve() {
	increaseParameter(radius_, 1);
}

std::string AreaAttack::getUpgradeDescription() const {
	return "Увеличение радиуса (текущий: " + std::to_string(radius_) + ")";
}
