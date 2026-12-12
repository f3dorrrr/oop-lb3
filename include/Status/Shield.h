#pragma once
#include "Status/IStatus.h"
#include <string>

class Shield : public IStatus {
public:
	explicit Shield(int block);

	StatusType getType() const override;
	std::string getName() const override;
	std::string getDescription() const override;
	void apply(Robot& robot) override;
	bool isExpired() const override;

	int absorbDamage(int damage);
	int getBlock() const;

private:
	int block_;
};
