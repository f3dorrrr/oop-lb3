#include "Status/Burn.h"
#include "Robot.h"
#include <stdexcept>

Burn::Burn(int damage_per_turn, int duration)
	: damage_per_turn_(damage_per_turn), duration_(duration) {
	if (damage_per_turn <= 0 || duration <= 0)
		throw std::invalid_argument("Некорректные параметры горения.");
}

StatusType Burn::getType() const {
	return StatusType::Burn;
}

std::string Burn::getName() const {
	return "Горение";
}

std::string Burn::getDescription() const {
	return "Наносит " + std::to_string(damage_per_turn_) + " урона в течение " +
		   std::to_string(duration_) + " ход(ов)";
}

void Burn::apply(Robot& robot) {
	if (isExpired()) return;
	robot.takeDamage(damage_per_turn_);
	duration_--;
}

bool Burn::isExpired() const {
	return duration_ <= 0;
}
