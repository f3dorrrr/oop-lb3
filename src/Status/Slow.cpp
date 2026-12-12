#include "Status/Slow.h"
#include <stdexcept>

Slow::Slow(int duration) : duration_(duration) {
	if (duration <= 0) throw std::invalid_argument("Некорректная длительность замедления.");
}

StatusType Slow::getType() const {
	return StatusType::Slow;
}

std::string Slow::getName() const {
	return "Замедление";
}

std::string Slow::getDescription() const {
	return "Запрещает передвижение на " + std::to_string(duration_) + " ход(ов)";
}

void Slow::apply(Robot&) {
	if (!isExpired()) --duration_;
}

bool Slow::isExpired() const {
	return duration_ <= 0;
}

int Slow::getDuration() const {
	return duration_;
}
