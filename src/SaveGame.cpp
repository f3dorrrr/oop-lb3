#include "SaveGame.h"

#include "Ability/AreaAttack.h"
#include "Ability/Heal.h"
#include "Ability/RangedAttack.h"
#include "Ability/Teleport.h"
#include "Status/Burn.h"
#include "Status/Shield.h"
#include "Status/Slow.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>

namespace {

constexpr char format[] = "ROBOT_GAME";
constexpr int version = 1;
constexpr int max_integer = std::numeric_limits<int>::max();

} // namespace

SaveGame::SaveGame(std::filesystem::path path) : path_(std::move(path)) {}

int SaveGame::readInt(std::istream& in, int min, int max, const char* field) const {
	int value;
	if (!(in >> value) || value < min || value > max)
		throw std::runtime_error(std::string("Некорректное поле сохранения: ") + field + ".");
	return value;
}

void SaveGame::expect(std::istream& in, const char* expected) const {
	std::string token;
	if (!(in >> std::setw(24) >> token) || token != expected)
		throw std::runtime_error(std::string("В сохранении отсутствует метка ") + expected + ".");
}

void SaveGame::write(GameMode mode, std::size_t level,
					 const Robot& player, const GameField& field) const {
	auto temporary = path_;
	temporary += "." + std::to_string(std::random_device{}()) + ".tmp";
	try {
		std::ofstream out(temporary, std::ios::trunc);
		if (!out) throw std::runtime_error("Не удалось открыть файл для записи.");

		const int width = field.getWidth();
		const int height = field.getHeight();
		out << format << ' ' << version << '\n'
			<< static_cast<int>(mode) << ' ' << level << '\n'
			<< width << ' ' << height << '\n';
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x)
				out << field.getCell(x, y)->getPassabilityCost() << ' ';
			out << '\n';
		}
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				const auto& statuses = field.getCell(x, y)->getStatuses();
				out << statuses.size() << '\n';
				for (const auto& status : statuses) writeStatus(out, *status);
			}
		}

		int x, y;
		field.getRobotPosition(player, x, y);
		out << "PLAYER " << x << ' ' << y << '\n';
		writeRobot(out, player);
		const auto& robots = field.getRobots();
		const auto is_enemy = [](const Robot* robot) {
			return robot->getTeam() == Team::ENEMY && robot->isAlive();
		};
		out << "ENEMIES " << std::count_if(robots.begin(), robots.end(), is_enemy) << '\n';
		for (const Robot* robot : robots) {
			if (!is_enemy(robot)) continue;
			field.getRobotPosition(*robot, x, y);
			out << x << ' ' << y << '\n';
			writeRobot(out, *robot);
		}
		out << "END\n";
		out.close();
		if (!out) throw std::runtime_error("Не удалось записать сохранение.");
		std::filesystem::rename(temporary, path_);
	} catch (...) {
		std::error_code ignored;
		std::filesystem::remove(temporary, ignored);
		throw;
	}
}

SavedGame SaveGame::read() const {
	std::ifstream in(path_);
	if (!in) throw std::runtime_error("Не удалось открыть файл сохранения.");

	expect(in, format);
	readInt(in, version, version, "версия");
	const auto mode = static_cast<GameMode>(readInt(in, 1, 3, "режим"));
	std::int64_t level;
	if (!(in >> level) || level <= 0 ||
		static_cast<std::uint64_t>(level) > std::numeric_limits<std::size_t>::max())
		throw std::runtime_error("Некорректный номер уровня.");

	const int width = readInt(in, 1, GameField::max_dimension, "ширина");
	const int height = readInt(in, 1, GameField::max_dimension, "высота");
	std::vector<std::vector<float>> terrain(height, std::vector<float>(width));
	for (auto& row : terrain) {
		for (float& cell : row) cell = readInt(in, 0, 2, "проходимость клетки");
	}

	auto field = std::make_unique<GameField>(width, height, terrain);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const int count = readInt(in, 0, field->isPassable(x, y) ? Cell::max_statuses : 0,
									  "статусы клетки");
			for (int i = 0; i < count; ++i) {
				if (!field->addCellStatus(x, y, readStatus(in)))
					throw std::runtime_error("Не удалось восстановить статус клетки.");
			}
		}
	}

	expect(in, "PLAYER");
	const int player_x = readInt(in, 0, width - 1, "координата игрока X");
	const int player_y = readInt(in, 0, height - 1, "координата игрока Y");
	auto player = readRobot(in, Team::ALLY);
	if (!field->placePlayer(*player, player_x, player_y))
		throw std::runtime_error("Нельзя разместить игрока в сохранённой клетке.");

	expect(in, "ENEMIES");
	const int enemy_count = readInt(in, 1, width * height - 1, "количество врагов");
	for (int i = 0; i < enemy_count; ++i) {
		const int x = readInt(in, 0, width - 1, "координата врага X");
		const int y = readInt(in, 0, height - 1, "координата врага Y");
		if (!field->addEnemy(readRobot(in, Team::ENEMY), x, y))
			throw std::runtime_error("Нельзя разместить врага в сохранённой клетке.");
	}

	expect(in, "END");
	in >> std::ws;
	if (!in.eof() || in.bad()) throw std::runtime_error("Некорректный конец сохранения.");
	return {mode, static_cast<std::size_t>(level), std::move(player), std::move(field)};
}

void SaveGame::writeRobot(std::ostream& out, const Robot& robot) const {
	const auto active_status = [](const auto& status) { return !status->isExpired(); };
	const auto active_count = std::count_if(robot.statuses_.begin(), robot.statuses_.end(), active_status);
	out << robot.max_health_ << ' ' << robot.current_health_ << ' '
		<< robot.attack_ << ' ' << robot.max_energy_ << ' ' << robot.current_energy_ << ' '
		<< robot.speed_ << ' ' << robot.experience_to_next_rank_ << ' '
		<< robot.experience_ << ' ' << robot.rank_ << '\n'
		<< robot.abilities_.size() << ' ' << active_count << '\n';
	for (const auto& ability : robot.abilities_) writeAbility(out, *ability);
	for (const auto& status : robot.statuses_) {
		if (active_status(status)) writeStatus(out, *status);
	}
}

std::unique_ptr<Robot> SaveGame::readRobot(std::istream& in, Team team) const {
	const int max_health = readInt(in, 1, max_integer, "максимальное здоровье");
	const int health = readInt(in, 1, max_health, "здоровье");
	const int attack = readInt(in, 0, max_integer, "атака");
	const int max_energy = readInt(in, 0, max_integer, "максимальная энергия");
	const int energy = readInt(in, 0, max_energy, "энергия");
	const int speed = readInt(in, 1, max_integer, "скорость");
	const int experience_limit = readInt(in, 1, max_integer, "порог опыта");
	const int experience = readInt(in, 0, experience_limit - 1, "опыт");
	const int rank = readInt(in, 1, max_integer, "ранг");
	const int ability_count = readInt(in, 1, Robot::max_abilities, "число способностей");
	const int status_count = readInt(in, 0, max_integer, "число статусов");

	auto robot = std::make_unique<Robot>(max_health, attack, max_energy, speed, experience_limit, team);
	robot->restoreProgress(health, energy, experience, rank);
	for (int i = 0; i < ability_count; ++i) {
		if (!robot->addAbility(readAbility(in)))
			throw std::runtime_error("В сохранении повторяется способность робота.");
	}
	for (int i = 0; i < status_count; ++i) {
		if (!robot->addStatus(readStatus(in)))
			throw std::runtime_error("В сохранении повторяется перегрузка робота.");
	}
	return robot;
}

void SaveGame::writeAbility(std::ostream& out, const IAbility& ability) const {
	if (const auto* area = dynamic_cast<const AreaAttack*>(&ability))
		out << "AREA " << area->damage_ << ' ' << area->radius_;
	else if (const auto* ranged = dynamic_cast<const RangedAttack*>(&ability))
		out << "RANGED " << ranged->damage_ << ' ' << ranged->range_;
	else if (const auto* heal = dynamic_cast<const Heal*>(&ability))
		out << "HEAL " << heal->heal_amount_;
	else if (const auto* teleport = dynamic_cast<const Teleport*>(&ability))
		out << "TELEPORT " << teleport->max_distance_;
	else
		throw std::runtime_error("Неизвестный тип способности.");
	out << ' ' << ability.getEnergyCost() << ' ' << ability.getLevel() << '\n';
}

std::unique_ptr<IAbility> SaveGame::readAbility(std::istream& in) const {
	std::string type;
	if (!(in >> std::setw(16) >> type) ||
		(type != "AREA" && type != "RANGED" && type != "HEAL" && type != "TELEPORT"))
		throw std::runtime_error("Неизвестный тип способности в сохранении.");

	const int value = readInt(in, 1, max_integer, "параметр способности");
	const bool is_attack = type == "AREA" || type == "RANGED";
	const int distance = is_attack ? readInt(in, 1, max_integer, "радиус атаки") : 0;
	const int energy = readInt(in, 1, max_integer, "стоимость способности");
	const int level = readInt(in, 1, max_integer, "уровень способности");

	if (type == "AREA") return std::make_unique<AreaAttack>(value, distance, energy, level);
	if (type == "RANGED") return std::make_unique<RangedAttack>(value, distance, energy, level);
	if (type == "HEAL") return std::make_unique<Heal>(value, energy, level);
	return std::make_unique<Teleport>(value, energy, level);
}

void SaveGame::writeStatus(std::ostream& out, const IStatus& status) const {
	switch (status.getType()) {
		case StatusType::Slow:
			out << "SLOW " << static_cast<const Slow&>(status).getDuration();
			break;
		case StatusType::Overload:
			out << "OVERLOAD";
			break;
		case StatusType::Burn: {
			const auto& burn = static_cast<const Burn&>(status);
			out << "BURN " << burn.damage_per_turn_ << ' ' << burn.duration_;
			break;
		}
		case StatusType::Shield:
			out << "SHIELD " << static_cast<const Shield&>(status).getBlock();
			break;
	}
	out << '\n';
}

std::unique_ptr<IStatus> SaveGame::readStatus(std::istream& in) const {
	std::string type;
	in >> std::setw(16) >> type;
	if (type == "SLOW") return std::make_unique<Slow>(readInt(in, 1, max_integer, "длительность"));
	if (type == "OVERLOAD") return IStatus::createDefault(StatusType::Overload);
	if (type == "BURN") {
		const int damage = readInt(in, 1, max_integer, "урон горения");
		const int duration = readInt(in, 1, max_integer, "длительность");
		return std::make_unique<Burn>(damage, duration);
	}
	if (type == "SHIELD") return std::make_unique<Shield>(readInt(in, 1, max_integer, "прочность щита"));
	throw std::runtime_error("Неизвестный статус в сохранении.");
}
