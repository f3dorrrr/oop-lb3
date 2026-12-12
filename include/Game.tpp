#include <stdexcept>
#include <utility>

template<class LevelStrategy>
Game<LevelStrategy>::Game(LevelStrategy strategy, AbilityKind starting_ability)
	: strategy_(std::move(strategy)),
	  player_(std::make_unique<Robot>(100, 10, 50, 2, 100, Team::ALLY)) {
	if (!player_->learnAbility(starting_ability))
		throw std::invalid_argument("Неизвестная начальная способность.");
	loadLevel(1);
}

template<class LevelStrategy>
Game<LevelStrategy>::Game(LevelStrategy strategy, std::size_t level_number,
						  std::unique_ptr<Robot> player, std::unique_ptr<GameField> field)
	: strategy_(std::move(strategy)), player_(std::move(player)), field_(std::move(field)),
	  level_number_(level_number) {
	if (!strategy_.hasLevel(level_number_))
		throw std::runtime_error("Сохранённый уровень недоступен в этом режиме.");
	if (!player_ || !field_ || !player_->isAlive() || player_->getTeam() != Team::ALLY)
		throw std::invalid_argument("Некорректное состояние игры.");
	int x, y;
	field_->getRobotPosition(*player_, x, y);
	enemies_remaining_ = countLivingEnemies();
	if (!field_->isValidPosition(x, y) || player_->abilityCount() == 0 || enemies_remaining_ == 0)
		throw std::invalid_argument("На сохранённом уровне отсутствует игрок или враги.");
}

template<class LevelStrategy>
void Game<LevelStrategy>::loadLevel(std::size_t number) {
	Level level = strategy_.makeLevel(number);
	if (!level.field || !level.field->placePlayer(*player_, level.start_x, level.start_y))
		throw std::logic_error("Не удалось разместить игрока на уровне.");

	if (number > 1) player_->prepareForNextLevel();
	field_ = std::move(level.field);
	level_number_ = number;
	enemies_remaining_ = countLivingEnemies();
	phase_ = GamePhase::Playing;
}

template<class LevelStrategy>
void Game<LevelStrategy>::move(int dx, int dy) {
	if (phase_ != GamePhase::Playing || dx < -1 || dx > 1 || dy < -1 || dy > 1) return;

	int x, y;
	field_->getRobotPosition(*player_, x, y);
	const bool moved = field_->moveRobot(x, y, x + dx, y + dy);
	message_ = field_->getLastInteractionLog();
	if (message_.empty())
		message_ = moved ? "Перемещение успешно." : "Перемещение невозможно.";
	endTurn();
}

template<class LevelStrategy>
AbilityResult Game<LevelStrategy>::useAbility(std::size_t index,
											   std::optional<AbilityOffset> offset) {
	if (phase_ != GamePhase::Playing) return AbilityResult::Unavailable;
	const auto result = player_->useAbility(index, *field_, offset);
	if (result != AbilityResult::OffsetRequired) updateProgress();
	return result;
}

template<class LevelStrategy>
bool Game<LevelStrategy>::skipSlowTurn() {
	if (phase_ != GamePhase::Playing || !player_->hasStatus(StatusType::Slow)) return false;
	message_ = "Робот замедлен и пропускает ход.";
	endTurn();
	return true;
}

template<class LevelStrategy>
void Game<LevelStrategy>::endTurn() {
	if (phase_ != GamePhase::Playing) return;
	player_->applyStatusEffects();
	field_->clearDefeatedRobots();
	if (player_->isAlive()) processEnemyTurns();
	for (Robot* robot : field_->getRobots()) {
		if (robot->isAlive()) robot->restoreEnergy(5);
	}
	updateProgress();
}

template<class LevelStrategy>
void Game<LevelStrategy>::processEnemyTurns() {
	constexpr int dx[] = {0, 0, -1, 1};
	constexpr int dy[] = {-1, 1, 0, 0};
	std::uniform_int_distribution<int> direction(0, 3);
	for (Robot* robot : field_->getRobots()) {
		if (!player_->isAlive()) return;
		if (robot->getTeam() != Team::ENEMY || !robot->isAlive()) continue;
		if (!robot->hasStatus(StatusType::Slow)) {
			int x, y;
			field_->getRobotPosition(*robot, x, y);
			const int step = direction(enemy_random_);
			field_->moveRobot(x, y, x + dx[step], y + dy[step]);
		}
		robot->applyStatusEffects();
		field_->clearDefeatedRobots();
	}
}

template<class LevelStrategy>
int Game<LevelStrategy>::countLivingEnemies() const {
	int count = 0;
	for (const Robot* robot : field_->getRobots()) {
		if (robot->getTeam() == Team::ENEMY && robot->isAlive()) ++count;
	}
	return count;
}

template<class LevelStrategy>
void Game<LevelStrategy>::updateProgress() {
	field_->clearDefeatedRobots();
	if (!player_->isAlive()) {
		phase_ = GamePhase::Defeat;
		return;
	}

	const int alive = countLivingEnemies();
	if (alive < enemies_remaining_) {
		const int experience = (enemies_remaining_ - alive) * 25;
		const int old_rank = player_->getRank();
		player_->gainExperience(experience);
		rewards_pending_ += player_->getRank() - old_rank;
		enemies_remaining_ = alive;
		if (!message_.empty()) message_ += '\n';
		message_ += "Получено " + std::to_string(experience) + " опыта.";
	}

	continueAfterRewards();
}

template<class LevelStrategy>
void Game<LevelStrategy>::continueAfterRewards() {
	if (rewards_pending_ > 0) {
		phase_ = GamePhase::RankReward;
	} else if (enemies_remaining_ > 0) {
		phase_ = GamePhase::Playing;
	} else if (strategy_.hasLevel(level_number_ + 1)) {
		loadLevel(level_number_ + 1);
		if (!message_.empty()) message_ += '\n';
		message_ += "Переход на уровень " + std::to_string(level_number_) + ".";
	} else {
		phase_ = GamePhase::Victory;
	}
}

template<class LevelStrategy>
bool Game<LevelStrategy>::upgradeAbility(std::size_t index) {
	if (phase_ != GamePhase::RankReward || !player_->upgradeAbility(index)) return false;
	finishReward();
	return true;
}

template<class LevelStrategy>
bool Game<LevelStrategy>::learnAbility(AbilityKind ability) {
	if (phase_ != GamePhase::RankReward || !player_->learnAbility(ability)) return false;
	finishReward();
	return true;
}

template<class LevelStrategy>
void Game<LevelStrategy>::skipReward() {
	if (phase_ == GamePhase::RankReward) finishReward();
}

template<class LevelStrategy>
void Game<LevelStrategy>::finishReward() {
	--rewards_pending_;
	message_.clear();
	continueAfterRewards();
}
