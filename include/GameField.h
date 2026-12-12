#pragma once
#include "Cell.h"
#include "Robot.h"
#include <memory>
#include <vector>
#include <string>

class GameField {
public:
	static constexpr int max_dimension = 100;

	GameField(int width, int height, const std::vector<std::vector<float>>& terrain);

	const Cell* getCell(int x, int y) const;
	bool addCellStatus(int x, int y, std::unique_ptr<IStatus> status);
	bool isPassable(int x, int y) const;
	// The session owns the player and keeps it alive while this field uses it.
	bool placePlayer(Robot& player, int x, int y);
	bool addEnemy(std::unique_ptr<Robot> enemy, int x, int y);
	void clearDefeatedRobots();
	bool moveRobot(int from_x, int from_y, int to_x, int to_y);
	bool teleportRobot(Robot& robot, int from_x, int from_y, int to_x, int to_y);

	const std::vector<Robot*>& getRobots() const;
	int getWidth() const;
	int getHeight() const;
	std::string getLastInteractionLog() const;

	void getRobotPosition(const Robot& robot, int& x, int& y) const;
	bool isValidPosition(int x, int y) const;

private:
	int width_;
	int height_;
	std::vector<std::vector<Cell>> cells_;
	std::vector<std::unique_ptr<Robot>> enemies_;
	std::vector<Robot*> robots_;
	std::string last_interaction_log_;

	Cell* findCell(int x, int y);
	bool placeRobot(Robot& robot, int x, int y);
	void relocate(Robot& robot, Cell& origin, Cell& destination);
	void applyCellStatuses(Robot& robot, Cell& cell);

};
