#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Ability/IAbility.h"
#include "Status/IStatus.h"

class GameField;

enum class Team { ALLY, ENEMY };
enum class AbilityKind { AreaAttack, RangedAttack, Heal, Teleport };

class Robot {
public:
	static constexpr int max_abilities = 4;
	static constexpr int health_per_rank = 20;

	Robot(int max_health, int attack, int max_energy, int speed, int experience_to_next_rank, Team team, int initial_rank = 1);
	~Robot();

	void takeDamage(int amount);
	void heal(int amount);
	void restoreEnergy(int amount);
	bool spendEnergy(int amount);
	void gainExperience(int amount);
	void prepareForNextLevel();
	void interactWith(Robot& other);

	int getCurrentHealth() const;
	int getMaxHealth() const;
	int getAttack() const;
	int getCurrentEnergy() const;
	int getMaxEnergy() const;
	int getExperience() const;
	int getExperienceToNextRank() const;
	int getRank() const;
	int getSpeed() const;
	Team getTeam() const;
	bool isAlive() const;
	std::string getName() const;

	// Способности
	bool learnAbility(AbilityKind kind);
	bool addAbility(std::unique_ptr<IAbility> ability);
	AbilityResult useAbility(std::size_t index, GameField& field,
							 std::optional<AbilityOffset> offset = std::nullopt);
	std::size_t abilityCount() const { return abilities_.size(); }
	const IAbility& getAbility(std::size_t index) const;
	bool upgradeAbility(std::size_t index);

	// Статусы
	bool addStatus(std::unique_ptr<IStatus> status);
	void removeStatus(StatusType type);
	bool hasStatus(StatusType type) const;
	void applyStatusEffects();

private:
	friend class SaveGame;

	int current_health_;
	int max_health_;
	int attack_;
	int current_energy_;
	int max_energy_;
	int experience_;
	int experience_to_next_rank_;
	int rank_;
	int speed_;
	Team team_;

	std::vector<std::unique_ptr<IAbility>> abilities_;
	std::vector<std::unique_ptr<IStatus>> statuses_;

	void advanceRanks(int gained_ranks);
	void restoreProgress(int health, int energy, int experience, int rank);
};
