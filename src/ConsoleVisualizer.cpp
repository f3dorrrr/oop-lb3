#include "ConsoleVisualizer.h"

#include "FilePalette.h"
#include "GameField.h"
#include "StandardPalette.h"

#include <array>
#include <iostream>

template<class Palette>
void ConsoleVisualizer<Palette>::cycleDisplayMode() {
	const int next_mode = (static_cast<int>(display_mode_) + 1) % static_cast<int>(DisplayMode::Count);
	display_mode_ = static_cast<DisplayMode>(next_mode);
}

template<class Palette>
std::string ConsoleVisualizer<Palette>::getDisplayModeName() const {
	switch (display_mode_) {
		case DisplayMode::Normal: return "Стандартный";
		case DisplayMode::Enemies: return "Подсветка врагов";
		case DisplayMode::Walls: return "Подсветка непроходимых клеток";
		case DisplayMode::Statuses: return "Подсветка клеток со статусами";
		case DisplayMode::Count: break;
	}
	return "Стандартный";
}

template<class Palette>
VisualEntity ConsoleVisualizer<Palette>::entityFor(const Cell& cell) const {
	if (const Robot* occupant = cell.getOccupant())
		return occupant->getTeam() == Team::ALLY ? VisualEntity::Player : VisualEntity::Enemy;

	const auto& statuses = cell.getStatuses();
	if (!statuses.empty()) {
		switch (statuses.front()->getType()) {
			case StatusType::Burn: return VisualEntity::Burn;
			case StatusType::Shield: return VisualEntity::Shield;
			case StatusType::Slow: return VisualEntity::Slow;
			case StatusType::Overload: return VisualEntity::Overload;
		}
	}
	if (!cell.isPassable()) return VisualEntity::Wall;
	return cell.getPassabilityCost() >= 2.0f ? VisualEntity::Swamp : VisualEntity::Floor;
}

template<class Palette>
bool ConsoleVisualizer<Palette>::isHighlighted(VisualEntity entity) const {
	switch (display_mode_) {
		case DisplayMode::Enemies: return entity == VisualEntity::Enemy;
		case DisplayMode::Walls: return entity == VisualEntity::Wall;
		case DisplayMode::Statuses:
			return entity == VisualEntity::Burn || entity == VisualEntity::Shield ||
				entity == VisualEntity::Slow || entity == VisualEntity::Overload;
		case DisplayMode::Normal:
		case DisplayMode::Count: return false;
	}
	return false;
}

template<class Palette>
void ConsoleVisualizer<Palette>::printSymbol(VisualEntity entity, bool apply_highlighting) const {
	const auto style = palette_.style(display_mode_, entity);
	const bool highlight = apply_highlighting && display_mode_ != DisplayMode::Normal;
	if (highlight) std::cout << (isHighlighted(entity) ? "\033[1m" : "\033[2m");
	if (style.color_code != 0) std::cout << "\033[" << style.color_code << 'm';
	std::cout << style.symbol;
	if (highlight || style.color_code != 0) std::cout << "\033[0m";
}

template<class Palette>
void ConsoleVisualizer<Palette>::renderLegend() const {
	constexpr std::array<const char*, static_cast<std::size_t>(VisualEntity::Count)> labels{
		"игрок", "враг", "стена", "пол", "болото", "горение", "щит", "замедление", "перегрузка"
	};
	std::cout << "\nЛегенда:";
	for (std::size_t index = 0; index < labels.size(); ++index) {
		std::cout << ' ';
		printSymbol(static_cast<VisualEntity>(index), false);
		std::cout << '-' << labels[index];
	}
	std::cout << '\n';
}

template<class Palette>
void ConsoleVisualizer<Palette>::render(const GameField* field, const Robot*) {
	if (!field) return;
	std::cout << "\n[Режим: " << getDisplayModeName() << "]\n";
	for (int y = 0; y < field->getHeight(); ++y) {
		for (int x = 0; x < field->getWidth(); ++x) {
			printSymbol(entityFor(*field->getCell(x, y)), true);
			std::cout << ' ';
		}
		std::cout << '\n';
	}
	renderLegend();
}

template<class Palette>
void ConsoleVisualizer<Palette>::renderStats(const Robot* player) {
	if (!player) return;
	std::cout << "\n=== Статистика игрока ===\n";
	std::cout << "HP: " << player->getCurrentHealth() << "/" << player->getMaxHealth() << "\n";
	std::cout << "Энергия: " << player->getCurrentEnergy() << "/" << player->getMaxEnergy() << "\n";
	std::cout << "Ранг: " << player->getRank() << "\n";
	std::cout << "Опыт: " << player->getExperience() << "/" << player->getExperienceToNextRank() << "\n";
	std::cout << "Атака: " << player->getAttack() << " | Скорость: " << player->getSpeed() << "\n";
	std::cout << "Статусы: ";
	bool any = false;
	if (player->hasStatus(StatusType::Shield))   { std::cout << "Щит "; any = true; }
	if (player->hasStatus(StatusType::Burn))     { std::cout << "Горение "; any = true; }
	if (player->hasStatus(StatusType::Slow))     { std::cout << "Замедление "; any = true; }
	if (player->hasStatus(StatusType::Overload)) { std::cout << "Перегрузка "; any = true; }
	if (!any) std::cout << "(нет)";
	std::cout << "\n=========================\n";
}
template<class Palette>
void ConsoleVisualizer<Palette>::renderAbilityResult(AbilityResult result) const {
	switch (result) {
		case AbilityResult::Applied: std::cout << "Способность применена.\n"; break;
		case AbilityResult::UnknownAbility: std::cout << "Такой способности нет.\n"; break;
		case AbilityResult::Overloaded: std::cout << "Перегрузка. Способность не активирована.\n"; break;
		case AbilityResult::NotEnoughEnergy: std::cout << "Недостаточно энергии.\n"; break;
		case AbilityResult::NoTarget: std::cout << "Нет целей в радиусе.\n"; break;
		case AbilityResult::OutOfRange: std::cout << "Смещение превышает дальность телепорта.\n"; break;
		case AbilityResult::BlockedDestination: std::cout << "Клетка назначения недоступна.\n"; break;
		case AbilityResult::Unavailable:
		case AbilityResult::OffsetRequired: break;
	}
}

template class ConsoleVisualizer<StandardPalette>;
template class ConsoleVisualizer<FilePalette>;
