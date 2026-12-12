#include "Status/Overload.h"

StatusType Overload::getType() const {
	return StatusType::Overload;
}

std::string Overload::getName() const {
	return "Перегрузка";
}

std::string Overload::getDescription() const {
	return "Запрещает использование способности";
}

void Overload::apply(Robot&) {}

bool Overload::isExpired() const {
	return false;
}
