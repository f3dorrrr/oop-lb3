#pragma once

#include <vector>
#include <memory>

#include "Status/IStatus.h"

class Robot;

class Cell {
public:
	static constexpr int max_statuses = 2;

	Cell();
	explicit Cell(float passability_cost);

	bool isPassable() const;
	bool isEmpty() const;
	const Robot* getOccupant() const;
	float getPassabilityCost() const;

	const std::vector<std::unique_ptr<IStatus>>& getStatuses() const;

private:
	friend class GameField;

	Robot* mutableOccupant();
	void setOccupant(Robot* robot);
	bool addStatus(std::unique_ptr<IStatus> status);
	void removeRandomStatus();

	float passability_cost_;
	Robot* occupant_;
	std::vector<std::unique_ptr<IStatus>> statuses_;
};
