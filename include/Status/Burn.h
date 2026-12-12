#pragma once
#include "IStatus.h"

class Burn : public IStatus {
private:
	friend class SaveGame;

	int damage_per_turn_;
	int duration_;

public:
	Burn(int damage_per_turn, int duration);

	StatusType getType() const override;
	std::string getName() const override;
	std::string getDescription() const override;
	void apply(Robot& robot) override;
	bool isExpired() const override;
};
