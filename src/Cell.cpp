#include "Cell.h"
#include "Status/IStatus.h"
#include <random>
#include <stdexcept>

Cell::Cell() : Cell(0.0f) {}

Cell::Cell(float passability_cost) : passability_cost_(passability_cost), occupant_(nullptr) {
	if (passability_cost != 0.0f && passability_cost != 1.0f && passability_cost != 2.0f)
		throw std::invalid_argument("Некорректная проходимость клетки.");
}

bool Cell::isPassable() const {
	return passability_cost_ > 0.0f;
}

bool Cell::isEmpty() const {
	return occupant_ == nullptr;
}

const Robot* Cell::getOccupant() const {
	return occupant_;
}

float Cell::getPassabilityCost() const {
	return passability_cost_;
}

Robot* Cell::mutableOccupant() {
	return occupant_;
}

void Cell::setOccupant(Robot* robot) {
	occupant_ = robot;
}

bool Cell::addStatus(std::unique_ptr<IStatus> status) {
	if (!isPassable() || !status || status->isExpired() || statuses_.size() == max_statuses)
		return false;
	statuses_.push_back(std::move(status));
	return true;
}

const std::vector<std::unique_ptr<IStatus>>& Cell::getStatuses() const {
	return statuses_;
}

void Cell::removeRandomStatus() {
	if (!statuses_.empty()) {
		std::mt19937 random(std::random_device{}());
		std::uniform_int_distribution<std::size_t> index(0, statuses_.size() - 1);
		statuses_.erase(statuses_.begin() + index(random));
	}
}
