#include "Status/IStatus.h"

#include "Status/Burn.h"
#include "Status/Overload.h"
#include "Status/Shield.h"
#include "Status/Slow.h"
#include <stdexcept>

std::unique_ptr<IStatus> IStatus::createDefault(StatusType type) {
	switch (type) {
		case StatusType::Slow: return std::make_unique<Slow>(2);
		case StatusType::Overload: return std::make_unique<Overload>();
		case StatusType::Burn: return std::make_unique<Burn>(5, 2);
		case StatusType::Shield: return std::make_unique<Shield>(10);
	}
	throw std::invalid_argument("Неизвестный тип статуса.");
}
