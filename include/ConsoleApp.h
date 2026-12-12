#pragma once

#include <filesystem>
#include <optional>

class ConsoleInput;
class IVisualizer;
class SaveGame;
enum class AbilityKind;
enum class GameMode;
template<class Strategy> class Game;

class ConsoleApp {
public:
	ConsoleApp(std::filesystem::path levels_file, std::filesystem::path controls_file);
	void run(IVisualizer& visualizer);

private:
	struct ActiveGame;

	ActiveGame loadGame(const SaveGame& saves) const;
	void play(ActiveGame session, const SaveGame& saves, ConsoleInput& input, IVisualizer& visualizer) const;
	std::optional<AbilityKind> chooseAbility(ConsoleInput& input) const;

	template<class Strategy>
	void chooseReward(Game<Strategy>& game, ConsoleInput& input) const;

	template<class Strategy>
	std::optional<ActiveGame> playSession(Game<Strategy>& game, GameMode mode, const SaveGame& saves,
										  ConsoleInput& input, IVisualizer& visualizer) const;

	std::filesystem::path levels_file_;
	std::filesystem::path controls_file_;
};
