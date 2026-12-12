#include "Robot.h"
#include "Ability/IAbility.h"
#include "Ability/AreaAttack.h"
#include "Ability/RangedAttack.h"
#include "Ability/Heal.h"
#include "Ability/Teleport.h"
#include "Status/IStatus.h"
#include "Status/Shield.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>

Robot::Robot(int max_health, int attack, int max_energy, int speed,
			 int experience_to_next_rank, Team team, int initial_rank)
	: current_health_(max_health), max_health_(max_health), attack_(attack),
	  current_energy_(max_energy), max_energy_(max_energy), experience_(0),
	  experience_to_next_rank_(experience_to_next_rank), rank_(1), speed_(speed), team_(team) {
	if (max_health <= 0 || attack < 0 || max_energy < 0 || speed <= 0 ||
		experience_to_next_rank <= 0 || initial_rank <= 0 ||
		(team != Team::ALLY && team != Team::ENEMY))
		throw std::invalid_argument("Некорректные параметры робота.");
	advanceRanks(initial_rank - 1);
}

void Robot::restoreProgress(int health, int energy, int experience, int rank) {
	if (health <= 0 || health > max_health_ || energy < 0 || energy > max_energy_ ||
		experience < 0 || experience >= experience_to_next_rank_ || rank <= 0)
		throw std::invalid_argument("Некорректное состояние робота.");
	current_health_ = health;
	current_energy_ = energy;
	experience_ = experience;
	rank_ = rank;
}

void Robot::prepareForNextLevel() {
	current_energy_ = 0;
	statuses_.clear();
}

Robot::~Robot() = default;

void Robot::takeDamage(int amount) {
	if (amount < 0) return;

	int remaining = amount;
	for (auto& status : statuses_) {
		if (remaining <= 0) break;
		if (status->getType() == StatusType::Shield) {
			Shield* shield = dynamic_cast<Shield*>(status.get());
			if (shield) remaining = shield->absorbDamage(remaining);
		}
	}

	current_health_ -= remaining;
	if (current_health_ < 0) current_health_ = 0;
}

void Robot::heal(int amount) {
	current_health_ += std::min(std::max(amount, 0), max_health_ - current_health_);
}

void Robot::restoreEnergy(int amount) {
	current_energy_ += std::min(std::max(amount, 0), max_energy_ - current_energy_);
}

bool Robot::spendEnergy(int amount) {
	if (amount < 0 || amount > current_energy_) return false;
	current_energy_ -= amount;
	return true;
}

void Robot::gainExperience(int amount) {
	if (amount <= 0) return;
	const auto total = static_cast<std::int64_t>(experience_) + amount;
	experience_ = static_cast<int>(total % experience_to_next_rank_);
	advanceRanks(static_cast<int>(total / experience_to_next_rank_));
}

void Robot::interactWith(Robot& other) {
	if (team_ == other.getTeam()) {
		other.heal(attack_);
	} else {
		other.takeDamage(attack_);
	}
}

void Robot::advanceRanks(int gained_ranks) {
	if (gained_ranks <= 0) return;
	constexpr int stat_limit = std::numeric_limits<int>::max();
	const auto increase = [gained_ranks](int value, int per_rank) {
		const auto result = value + static_cast<std::int64_t>(gained_ranks) * per_rank;
		return static_cast<int>(std::min(result, static_cast<std::int64_t>(stat_limit)));
	};

	rank_ = increase(rank_, 1);
	max_health_ = increase(max_health_, health_per_rank);
	attack_ = increase(attack_, 3);
	max_energy_ = increase(max_energy_, 10);
	speed_ = increase(speed_, 1);
	current_health_ = max_health_;
	current_energy_ = max_energy_;
}

int Robot::getCurrentHealth() const {
	return current_health_;
}

int Robot::getMaxHealth() const {
	return max_health_;
}

int Robot::getAttack() const {
	return attack_;
}

int Robot::getCurrentEnergy() const {
	return current_energy_;
}

int Robot::getMaxEnergy() const {
	return max_energy_;
}

int Robot::getExperience() const {
	return experience_;
}

int Robot::getExperienceToNextRank() const {
	return experience_to_next_rank_;
}

int Robot::getRank() const {
	return rank_;
}

Team Robot::getTeam() const {
	return team_;
}

int Robot::getSpeed() const {
	return speed_;
}

bool Robot::isAlive() const {
	return current_health_ > 0;
}

std::string Robot::getName() const {
	return (team_ == Team::ALLY) ? "Игрок" : "Враг";
}

bool Robot::learnAbility(AbilityKind kind) {
	std::unique_ptr<IAbility> ability;
	switch (kind) {
		case AbilityKind::AreaAttack: ability = std::make_unique<AreaAttack>(15, 1, 10); break;
		case AbilityKind::RangedAttack: ability = std::make_unique<RangedAttack>(20, 3, 15); break;
		case AbilityKind::Heal: ability = std::make_unique<Heal>(30, 20); break;
		case AbilityKind::Teleport: ability = std::make_unique<Teleport>(5, 25); break;
	}
	return addAbility(std::move(ability));
}

bool Robot::addAbility(std::unique_ptr<IAbility> ability) {
	if (!ability || abilities_.size() == max_abilities) return false;
	for (const auto& known : abilities_) {
		if (known->getName() == ability->getName()) return false;
	}
	abilities_.push_back(std::move(ability));
	return true;
}

const IAbility& Robot::getAbility(std::size_t index) const {
	return *abilities_.at(index);
}

bool Robot::upgradeAbility(std::size_t index) {
	if (index >= abilities_.size()) return false;
	abilities_[index]->upgrade();
	return true;
}

AbilityResult Robot::useAbility(std::size_t index, GameField& field,
								std::optional<AbilityOffset> offset) {
	if (index >= abilities_.size()) return AbilityResult::UnknownAbility;
	if (hasStatus(StatusType::Overload)) {
		removeStatus(StatusType::Overload);
		return AbilityResult::Overloaded;
	}
	return abilities_[index]->use(*this, field, offset);
}

bool Robot::addStatus(std::unique_ptr<IStatus> status) {
	if (!status || status->isExpired()) return false;
	if (status->getType() == StatusType::Overload && hasStatus(StatusType::Overload)) return false;
	statuses_.push_back(std::move(status));
	return true;
}

void Robot::removeStatus(StatusType type) {
	statuses_.erase(
		std::remove_if(statuses_.begin(), statuses_.end(),
			[type](const auto& status) { return status->getType() == type; }),
		statuses_.end()
	);
}

bool Robot::hasStatus(StatusType type) const {
	for (const auto& status : statuses_) {
		if (status->getType() == type && !status->isExpired()) return true;
	}
	return false;
}

void Robot::applyStatusEffects() {
	for (auto& status : statuses_) {
		status->apply(*this);
	}

	statuses_.erase(
		std::remove_if(statuses_.begin(), statuses_.end(),
			[](const auto& status) { return status->isExpired(); }),
		statuses_.end()
	);
}
