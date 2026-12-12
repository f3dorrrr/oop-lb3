#include "Ability/Teleport.h"
#include "Robot.h"
#include "GameField.h"
#include <cstdint>
#include <cstdlib>

Teleport::Teleport(int max_distance, int energy_cost, int level)
	: IAbility(energy_cost, level), max_distance_(positiveParameter(max_distance)) {}

std::string Teleport::getName() const {
	return "Телепортация";
}

AbilityResult Teleport::use(Robot& robot, GameField& field,
							std::optional<AbilityOffset> offset) {
	if (robot.getCurrentEnergy() < getEnergyCost()) return AbilityResult::NotEnoughEnergy;
	if (!offset) return AbilityResult::OffsetRequired;

	const auto dx = static_cast<std::int64_t>(offset->x);
	const auto dy = static_cast<std::int64_t>(offset->y);
	if (std::abs(dx) + std::abs(dy) > max_distance_) return AbilityResult::OutOfRange;

	int x, y;
	field.getRobotPosition(robot, x, y);
	const auto target_x = x + dx;
	const auto target_y = y - dy;
	if (target_x < 0 || target_x >= field.getWidth() ||
		target_y < 0 || target_y >= field.getHeight())
		return AbilityResult::BlockedDestination;

	if (!field.teleportRobot(robot, x, y, static_cast<int>(target_x), static_cast<int>(target_y)))
		return AbilityResult::BlockedDestination;

	robot.spendEnergy(getEnergyCost());
	return AbilityResult::Applied;
}

void Teleport::improve() {
	reduceEnergyCost();
}

std::string Teleport::getUpgradeDescription() const {
	return "Снижение стоимости энергии (текущая: " + std::to_string(getEnergyCost()) + ")";
}
