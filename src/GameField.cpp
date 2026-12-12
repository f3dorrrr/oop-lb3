#include "GameField.h"
#include <stdexcept>
#include <string>
#include <algorithm>
#include <memory>

GameField::GameField(int width, int height, const std::vector<std::vector<float>>& terrain)
	: width_(width), height_(height) {

	if (width <= 0 || height <= 0 || width > max_dimension || height > max_dimension) {
		throw std::invalid_argument("Размеры поля вне допустимого диапазона");
	}
	if (terrain.size() != static_cast<std::size_t>(height) ||
		std::any_of(terrain.begin(), terrain.end(), [width](const auto& row) {
			return row.size() != static_cast<std::size_t>(width);
		})) {
		throw std::invalid_argument("Несоответствие размеров карты и поля");
	}

	cells_.resize(height);
	for (int y = 0; y < height; ++y) {
		cells_[y].resize(width);
		for (int x = 0; x < width; ++x) {
			cells_[y][x] = Cell(terrain[y][x]);
		}
	}

}

bool GameField::isValidPosition(int x, int y) const {
	return (x >= 0 && x < width_) && (y >= 0 && y < height_);
}

Cell* GameField::findCell(int x, int y) {
	return isValidPosition(x, y) ? &cells_[y][x] : nullptr;
}

const Cell* GameField::getCell(int x, int y) const {
	return isValidPosition(x, y) ? &cells_[y][x] : nullptr;
}

bool GameField::isPassable(int x, int y) const {
	if (!isValidPosition(x, y)) return false;
	return cells_[y][x].isPassable();
}

bool GameField::placeRobot(Robot& robot, int x, int y) {
	Cell* cell = findCell(x, y);
	if (!robot.isAlive() || !cell || !cell->isPassable() || !cell->isEmpty()) return false;
	if (std::find(robots_.begin(), robots_.end(), &robot) != robots_.end()) return false;
	robots_.push_back(&robot);
	cell->setOccupant(&robot);
	return true;
}

bool GameField::placePlayer(Robot& player, int x, int y) {
	if (player.getTeam() != Team::ALLY) return false;
	if (std::any_of(robots_.begin(), robots_.end(), [](const Robot* robot) {
			return robot->getTeam() == Team::ALLY;
		})) return false;
	return placeRobot(player, x, y);
}

bool GameField::addEnemy(std::unique_ptr<Robot> enemy, int x, int y) {
	if (!enemy || enemy->getTeam() != Team::ENEMY) return false;
	enemies_.push_back(std::move(enemy));
	try {
		if (placeRobot(*enemies_.back(), x, y)) return true;
	} catch (...) {
		enemies_.pop_back();
		throw;
	}
	enemies_.pop_back();
	return false;
}

void GameField::clearDefeatedRobots() {
	for (auto& row : cells_) {
		for (auto& cell : row) {
			const Robot* robot = cell.getOccupant();
			if (robot && !robot->isAlive()) cell.setOccupant(nullptr);
		}
	}
}

bool GameField::moveRobot(int from_x, int from_y, int to_x, int to_y) {
	last_interaction_log_.clear();
	if (!isValidPosition(from_x, from_y) || !isValidPosition(to_x, to_y)) return false;

	Cell* from_cell = findCell(from_x, from_y);
	if (from_cell->isEmpty()) return false;
	Robot* robot = from_cell->mutableOccupant();
	if (!robot->isAlive()) return false;

	const int dx = (to_x > from_x) - (to_x < from_x);
	const int dy = (to_y > from_y) - (to_y < from_y);
	if (dx == 0 && dy == 0) return false;

	int remaining_speed = robot->getSpeed();
	int current_x = from_x, current_y = from_y;
	bool moved = false;

	while (remaining_speed > 0) {
		int next_x = current_x + dx;
		int next_y = current_y + dy;
		if (!isValidPosition(next_x, next_y)) break;
		Cell* next_cell = findCell(next_x, next_y);
		if (!next_cell->isPassable()) break;

		if (!next_cell->isEmpty()) {
			Robot* other = next_cell->mutableOccupant();
			robot->interactWith(*other);
			if (!last_interaction_log_.empty()) last_interaction_log_ += '\n';
			if (robot->getTeam() == other->getTeam()) {
				last_interaction_log_ += "  Лечение! " + std::to_string(other->getCurrentHealth())
									  + "/" + std::to_string(other->getMaxHealth()) + " HP";
			} else {
				last_interaction_log_ += "  Атака! Враг HP: " + std::to_string(other->getCurrentHealth())
									  + "/" + std::to_string(other->getMaxHealth());
			}
			if (!robot->isAlive()) cells_[current_y][current_x].setOccupant(nullptr);
			if (!other->isAlive()) next_cell->setOccupant(nullptr);
			return true;
		}

		float cost = next_cell->getPassabilityCost();
		if (cost > remaining_speed) break;

		relocate(*robot, cells_[current_y][current_x], *next_cell);
		applyCellStatuses(*robot, *next_cell);

		current_x = next_x;
		current_y = next_y;
		remaining_speed -= static_cast<int>(cost);
		moved = true;
	}
	return moved;
}

const std::vector<Robot*>& GameField::getRobots() const { return robots_; }
int GameField::getWidth() const { return width_; }
int GameField::getHeight() const { return height_; }
std::string GameField::getLastInteractionLog() const { return last_interaction_log_; }

void GameField::getRobotPosition(const Robot& robot, int& x, int& y) const {
	for (int row = 0; row < height_; ++row)
		for (int col = 0; col < width_; ++col)
			if (cells_[row][col].getOccupant() == &robot) { x = col; y = row; return; }
	x = -1; y = -1;
}

bool GameField::addCellStatus(int x, int y, std::unique_ptr<IStatus> status) {
	Cell* cell = findCell(x, y);
	return cell && cell->addStatus(std::move(status));
}

void GameField::relocate(Robot& robot, Cell& origin, Cell& destination) {
	origin.setOccupant(nullptr);
	destination.setOccupant(&robot);
}

void GameField::applyCellStatuses(Robot& robot, Cell& cell) {
	for (const auto& status : cell.getStatuses()) {
		auto effect = IStatus::createDefault(status->getType());
		const auto name = effect->getName();
		if (!robot.addStatus(std::move(effect))) continue;
		if (!last_interaction_log_.empty()) last_interaction_log_ += '\n';
		last_interaction_log_ += robot.getName() + " получил статус: " + name + ".";
	}
	cell.removeRandomStatus();
}

bool GameField::teleportRobot(Robot& robot, int from_x, int from_y, int to_x, int to_y) {
	if (!isValidPosition(from_x, from_y) || !isValidPosition(to_x, to_y)) return false;
	Cell* from_cell = findCell(from_x, from_y);
	if (!robot.isAlive() || from_cell->getOccupant() != &robot) return false;
	Cell* to_cell = findCell(to_x, to_y);
	if (!to_cell->isPassable() || !to_cell->isEmpty()) return false;
	relocate(robot, *from_cell, *to_cell);
	return true;
}
