#pragma once

#include <cstddef>
#include <memory>
#include <random>
#include <string>
#include <utility>

#include "Ability/IAbility.h"
#include "Level.h"

enum class GamePhase { Playing, RankReward, Victory, Defeat, MainMenu };

template<class LevelStrategy>
class Game {
public:
	Game(LevelStrategy strategy, AbilityKind starting_ability);
	Game(LevelStrategy strategy, std::size_t level_number,
		 std::unique_ptr<Robot> player, std::unique_ptr<GameField> field);

	const GameField& field() const { return *field_; }
	const Robot& player() const { return *player_; }
	std::size_t levelNumber() const { return level_number_; }
	GamePhase phase() const { return phase_; }
	std::string takeMessage() { return std::exchange(message_, {}); }

	void move(int dx, int dy);
	AbilityResult useAbility(std::size_t index, std::optional<AbilityOffset> offset = std::nullopt);
	void endTurn();
	bool skipSlowTurn();
	bool upgradeAbility(std::size_t index);
	bool learnAbility(AbilityKind ability);
	void skipReward();
	void returnToMenu() { phase_ = GamePhase::MainMenu; }

private:
	LevelStrategy strategy_;
	std::unique_ptr<Robot> player_;
	std::unique_ptr<GameField> field_;
	std::mt19937 enemy_random_{std::random_device{}()};
	std::size_t level_number_ = 1;
	GamePhase phase_ = GamePhase::Playing;
	int enemies_remaining_ = 0;
	int rewards_pending_ = 0;
	std::string message_;

	void loadLevel(std::size_t number);
	void processEnemyTurns();
	int countLivingEnemies() const;
	void updateProgress();
	void continueAfterRewards();
	void finishReward();
};

#include "Game.tpp"
