#include "Ability/IAbility.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

IAbility::IAbility(int energy_cost, int level)
	: energy_cost_(positiveParameter(energy_cost)), level_(positiveParameter(level)) {}

int IAbility::positiveParameter(int value) {
	if (value <= 0) throw std::invalid_argument("Параметр способности должен быть положительным.");
	return value;
}

void IAbility::increaseParameter(int& value, int amount) const {
	value += std::min(amount, std::numeric_limits<int>::max() - value);
}

void IAbility::reduceEnergyCost() {
	if (energy_cost_ > 5) energy_cost_ = std::max(5, energy_cost_ - 5);
}

void IAbility::upgrade() {
	if (level_ == std::numeric_limits<int>::max()) return;
	improve();
	++level_;
}
