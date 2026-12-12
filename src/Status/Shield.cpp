#include "Status/Shield.h"
#include <algorithm>
#include <stdexcept>

Shield::Shield(int block) : block_(block) {
	if (block <= 0) throw std::invalid_argument("Некорректная прочность щита.");
}

StatusType Shield::getType() const { return StatusType::Shield; }
std::string Shield::getName() const { return "Щит"; }
std::string Shield::getDescription() const {
	return "Блокирует " + std::to_string(block_) + " урона";
}
void Shield::apply(Robot&) {}
bool Shield::isExpired() const { return block_ <= 0; }
int Shield::getBlock() const { return block_; }

int Shield::absorbDamage(int damage) {
	if (damage <= 0) return 0;
	const int absorbed = std::min(damage, block_);
	block_ -= absorbed;
	return damage - absorbed;
}
