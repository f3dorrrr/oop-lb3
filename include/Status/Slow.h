#pragma once
#include "IStatus.h"

class Slow : public IStatus {
private:
	int duration_;

public:
	explicit Slow(int duration);

	StatusType getType() const override;
	std::string getName() const override;
	std::string getDescription() const override;
	void apply(Robot& robot) override;
	bool isExpired() const override;

	int getDuration() const;
};
