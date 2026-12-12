#pragma once
#include "IStatus.h"

class Overload : public IStatus {
public:
	StatusType getType() const override;
	std::string getName() const override;
	std::string getDescription() const override;
	void apply(Robot& robot) override;
	bool isExpired() const override;
};
