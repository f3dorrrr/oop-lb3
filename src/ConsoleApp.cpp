#include "ConsoleApp.h"

#include "ConsoleInput.h"
#include "IVisualizer.h"
#include "Game.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include "SaveGame.h"

#include <iostream>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

constexpr std::size_t random_level_count = 5;

struct ConsoleApp::ActiveGame {
	GameMode mode;
	std::variant<Game<FixedLevels>, Game<RandomLevels<random_level_count>>, Game<EndlessLevels>> game;
};

ConsoleApp::ActiveGame ConsoleApp::loadGame(const SaveGame& saves) const {
	auto saved = saves.read();
	switch (saved.mode) {
		case GameMode::Fixed:
			return {saved.mode, Game(FixedLevels(levels_file_.string()), saved.level,
									 std::move(saved.player), std::move(saved.field))};
		case GameMode::Random:
			return {saved.mode, Game(RandomLevels<random_level_count>{}, saved.level,
									 std::move(saved.player), std::move(saved.field))};
		case GameMode::Endless:
			return {saved.mode, Game(EndlessLevels{}, saved.level,
									 std::move(saved.player), std::move(saved.field))};
	}
	throw std::logic_error("Неизвестный режим игры.");
}

std::optional<AbilityKind> ConsoleApp::chooseAbility(ConsoleInput& input) const {
	std::cout << "1 — Удар вокруг\n2 — Дальний удар\n"
				 "3 — Лечение\n4 — Телепортация\n0 — Назад\nВыбор: ";
	const auto choice = input.readKey();
	if (!choice) return std::nullopt;
	switch (*choice) {
		case '1': return AbilityKind::AreaAttack;
		case '2': return AbilityKind::RangedAttack;
		case '3': return AbilityKind::Heal;
		case '4': return AbilityKind::Teleport;
		case '0': return std::nullopt;
		default: std::cout << "Неизвестный вариант.\n"; return std::nullopt;
	}
}

template<class Strategy>
void ConsoleApp::chooseReward(Game<Strategy>& game, ConsoleInput& input) const {
	std::cout << "\nРанг повышен. Выберите награду.\n"
				 "1 — Улучшить способность\n2 — Получить новую\n"
				 "0 — Пропустить\n";
	const char menu_key = input.key(CommandKind::Menu);
	std::cout << (menu_key >= '0' && menu_key <= '2' ? '3' : menu_key)
			  << " — В главное меню\nВыбор: ";
	const auto choice = input.readKey();
	if (!choice) {
		game.returnToMenu();
		return;
	}

	switch (*choice) {
		case '1': {
			for (std::size_t index = 0; index < game.player().abilityCount(); ++index) {
				const auto& ability = game.player().getAbility(index);
				std::cout << index + 1 << " — " << ability.getName()
						  << " (ур. " << ability.getLevel() << "). "
						  << ability.getUpgradeDescription() << '\n';
			}
			std::cout << "Номер способности (0 — назад): ";
			const auto index = input.readKey();
			if (!index) {
				game.returnToMenu();
			} else if (*index != '0' && (*index < '1' || *index > '9' ||
					   !game.upgradeAbility(static_cast<std::size_t>(*index - '1')))) {
				std::cout << "Такой способности нет.\n";
			}
			break;
		}
		case '2': {
			const auto ability = chooseAbility(input);
			if (ability && !game.learnAbility(*ability)) {
				std::cout << "Эта способность уже есть.\n";
			}
			break;
		}
		case '0': game.skipReward(); break;
		default:
			if (*choice == '3' || input.commandFor(*choice) == CommandKind::Menu)
				game.returnToMenu();
			else
				std::cout << "Неизвестный вариант.\n";
			break;
	}
}

template<class Strategy>
std::optional<ConsoleApp::ActiveGame> ConsoleApp::playSession(
	Game<Strategy>& game, GameMode mode, const SaveGame& saves,
	ConsoleInput& input, IVisualizer& visualizer) const {
	bool show_field = true;
	while (game.phase() != GamePhase::MainMenu) {
		const auto message = game.takeMessage();
		if (!message.empty()) std::cout << message << '\n';
		if (game.phase() == GamePhase::Victory) {
			std::cout << "Победа! Все уровни пройдены.\n";
			return std::nullopt;
		}
		if (game.phase() == GamePhase::Defeat) {
			std::cout << "Поражение! Ваш робот уничтожен на уровне "
					  << game.levelNumber() << ".\n";
			return std::nullopt;
		}
		if (game.phase() == GamePhase::RankReward) {
			chooseReward(game, input);
			show_field = true;
			continue;
		}
		if (game.skipSlowTurn()) {
			show_field = true;
			continue;
		}

		if (show_field) {
			std::cout << "\nУровень " << game.levelNumber() << '\n';
			visualizer.render(&game.field(), &game.player());
			visualizer.renderStats(&game.player());
		}
		std::cout << input.key(CommandKind::Up) << '/' << input.key(CommandKind::Left)
				  << '/' << input.key(CommandKind::Down) << '/' << input.key(CommandKind::Right)
				  << " — движение | " << input.key(CommandKind::View) << " — вид поля | "
				  << input.key(CommandKind::Save) << " — сохранить | "
				  << input.key(CommandKind::Load) << " — загрузить | "
				  << input.key(CommandKind::Menu) << " — в главное меню\n";
		for (std::size_t index = 0; index < game.player().abilityCount(); ++index) {
			const auto command = static_cast<CommandKind>(static_cast<int>(CommandKind::Ability1) + index);
			const auto& ability = game.player().getAbility(index);
			std::cout << input.key(command) << " — " << ability.getName()
					  << " (" << ability.getEnergyCost() << " энергии)\n";
		}
		std::cout << input.key(CommandKind::EndTurn) << " — завершить ход\nВыбор: ";
		const auto command = input.readCommand();
		if (!command) return std::nullopt;

		show_field = true;
		switch (*command) {
			case CommandKind::Up: game.move(0, -1); break;
			case CommandKind::Left: game.move(-1, 0); break;
			case CommandKind::Down: game.move(0, 1); break;
			case CommandKind::Right: game.move(1, 0); break;
			case CommandKind::EndTurn: game.endTurn(); break;
			case CommandKind::Menu: game.returnToMenu(); break;
			case CommandKind::Save:
				try {
					saves.write(mode, game.levelNumber(), game.player(), game.field());
					std::cout << "Игра сохранена в " << saves.path().filename().string() << ".\n";
				} catch (const std::exception& error) {
					std::cout << "Не удалось сохранить игру. " << error.what() << '\n';
				}
				show_field = false;
				break;
			case CommandKind::Load:
				try {
					return loadGame(saves);
				} catch (const std::exception& error) {
					std::cout << "Не удалось загрузить игру. " << error.what() << '\n';
					show_field = false;
				}
				break;
			case CommandKind::View: visualizer.cycleDisplayMode(); break;
			case CommandKind::Ability1:
			case CommandKind::Ability2:
			case CommandKind::Ability3:
			case CommandKind::Ability4: {
				const auto index = static_cast<std::size_t>(
					static_cast<int>(*command) - static_cast<int>(CommandKind::Ability1));
				auto result = game.useAbility(index);
				if (result == AbilityResult::OffsetRequired) {
					std::cout << "Введите смещение x y от робота (0, 0). "
							  << "По x: плюс — вправо, минус — влево. По y: плюс — вверх, минус — вниз. "
							  << "Макс. дальность: " << game.player().getAbility(index).targetRange() << ".\nВыбор: ";
					const auto offset = input.readOffset();
					if (!offset) {
						std::cout << "Нужно ввести два целых числа.\n";
						show_field = false;
						break;
					}
					result = game.useAbility(index, *offset);
				}
				visualizer.renderAbilityResult(result);
				break;
			}
			case CommandKind::Count:
			case CommandKind::Unknown:
				std::cout << "Неизвестная команда.\n";
				show_field = false;
				break;
		}
	}
	return std::nullopt;
}

void ConsoleApp::play(ActiveGame session, const SaveGame& saves, ConsoleInput& input,
                     IVisualizer& visualizer) const {
	visualizer.resetDisplayMode();
	while (true) {
		auto loaded = std::visit([&](auto& game) {
			return playSession(game, session.mode, saves, input, visualizer);
		}, session.game);
		if (!loaded) return;
		session = std::move(*loaded);
		std::cout << "Игра загружена.\n";
	}
}

ConsoleApp::ConsoleApp(std::filesystem::path levels_file, std::filesystem::path controls_file)
	: levels_file_(std::move(levels_file)), controls_file_(std::move(controls_file)) {}

void ConsoleApp::run(IVisualizer& visualizer) {
	const SaveGame saves(std::filesystem::current_path() / "savegame.txt");
	ConsoleInput input(std::cin, controls_file_);
	if (!input.configError().empty()) {
		std::cout << "Используется стандартное управление. " << input.configError() << '\n';
	}
	while (true) {
		std::cout << "\nГлавное меню\n1 — Новая игра\n2 — Загрузить игру\n0 — Выйти\nВыбор: ";
		const auto action = input.readKey();
		if (!action || *action == '0') return;
		if (*action == '2') {
			try {
				auto loaded = loadGame(saves);
				std::cout << "Игра загружена.\n";
				play(std::move(loaded), saves, input, visualizer);
			} catch (const std::exception& error) {
				std::cout << "Не удалось загрузить игру. " << error.what() << '\n';
			}
			continue;
		}
		if (*action != '1') {
			std::cout << "Неизвестный пункт меню.\n";
			continue;
		}

		std::cout << "\nРежим игры\n1 — Фиксированные уровни\n"
				  << "2 — Случайные уровни (" << random_level_count << ")\n"
				  << "3 — Бесконечный режим\n0 — Назад\nВыбор: ";
		const auto mode = input.readKey();
		if (!mode) return;
		if (*mode == '0') continue;
		if (*mode < '1' || *mode > '3') {
			std::cout << "Неизвестный режим.\n";
			continue;
		}

		std::cout << "\nВыберите начальную способность.\n";
		const auto ability = chooseAbility(input);
		if (!ability) continue;
		try {
			switch (*mode) {
				case '1':
					play({GameMode::Fixed, Game(FixedLevels(levels_file_.string()), *ability)},
						 saves, input, visualizer);
					break;
				case '2':
					play({GameMode::Random, Game(RandomLevels<random_level_count>{}, *ability)},
						 saves, input, visualizer);
					break;
				case '3':
					play({GameMode::Endless, Game(EndlessLevels{}, *ability)},
						 saves, input, visualizer);
					break;
			}
		} catch (const std::exception& error) {
			std::cout << "Ошибка игры. " << error.what() << '\n';
		}
	}
}
