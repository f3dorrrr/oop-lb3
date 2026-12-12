#pragma once
#include <memory>
#include <string>

class Robot;

enum class StatusType {
	Slow,
	Overload,
	Burn,
	Shield
};

class IStatus {
public:
	virtual ~IStatus() = default;
	static std::unique_ptr<IStatus> createDefault(StatusType type);

	virtual StatusType getType() const = 0;
	virtual std::string getName() const = 0;
	virtual std::string getDescription() const = 0;
	virtual void apply(Robot& robot) = 0;
	virtual bool isExpired() const = 0;
};
