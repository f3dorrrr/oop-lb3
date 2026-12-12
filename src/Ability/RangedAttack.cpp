#include "Ability/RangedAttack.h"
#include "Robot.h"
#include "GameField.h"
#include <cstdlib>

RangedAttack::RangedAttack(int damage, int range, int energy_cost, int level)
	: IAbility(energy_cost, level), damage_(positiveParameter(damage)), range_(positiveParameter(range)) {}

std::string RangedAttack::getName() const {
	return "Дальний удар";
}

AbilityResult RangedAttack::use(Robot& robot, GameField& field, std::optional<AbilityOffset>) {
	if (!robot.spendEnergy(getEnergyCost())) {
		return AbilityResult::NotEnoughEnergy;
	}

	int x, y;
	field.getRobotPosition(robot, x, y);

	Robot* target = nullptr;
	int nearest_distance = range_;

	for (auto* other : field.getRobots()) {
		if (other && other != &robot && other->isAlive() && other->getTeam() != robot.getTeam()) {
			int ox, oy;
			field.getRobotPosition(*other, ox, oy);
			int dist = std::abs(ox - x) + std::abs(oy - y);
			if (dist <= range_ && (!target || dist < nearest_distance)) {
				nearest_distance = dist;
				target = other;
			}
		}
	}

	if (!target) return AbilityResult::NoTarget;
	target->takeDamage(damage_);
	target->addStatus(IStatus::createDefault(StatusType::Burn));

	return AbilityResult::Applied;
}

void RangedAttack::improve() {
	increaseParameter(damage_, 5);
}

std::string RangedAttack::getUpgradeDescription() const {
	return "Увеличение урона (текущий: " + std::to_string(damage_) + ")";
}
