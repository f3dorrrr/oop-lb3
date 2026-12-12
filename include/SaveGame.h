#pragma once

#include <filesystem>
#include <iosfwd>
#include <memory>

#include "SavedGame.h"

class SaveGame {
public:
	explicit SaveGame(std::filesystem::path path);
	const std::filesystem::path& path() const { return path_; }
	void write(GameMode mode, std::size_t level, const Robot& player, const GameField& field) const;
	SavedGame read() const;

private:
	std::filesystem::path path_;

	int readInt(std::istream& in, int min, int max, const char* field) const;
	void expect(std::istream& in, const char* expected) const;
	void writeRobot(std::ostream& out, const Robot& robot) const;
	std::unique_ptr<Robot> readRobot(std::istream& in, Team team) const;
	void writeAbility(std::ostream& out, const IAbility& ability) const;
	std::unique_ptr<IAbility> readAbility(std::istream& in) const;
	void writeStatus(std::ostream& out, const IStatus& status) const;
	std::unique_ptr<IStatus> readStatus(std::istream& in) const;
};
