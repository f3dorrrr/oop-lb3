#pragma once

#include "IVisualizer.h"
#include "VisualStyle.h"

#include <utility>

class Cell;

template<class Palette>
class ConsoleVisualizer : public IVisualizer {
public:
	explicit ConsoleVisualizer(Palette palette = Palette{}) : palette_(std::move(palette)) {}

	void render(const GameField* field, const Robot* player) override;
	void renderStats(const Robot* player) override;
	void renderAbilityResult(AbilityResult result) const override;
	void resetDisplayMode() override { display_mode_ = DisplayMode::Normal; }
	void cycleDisplayMode() override;
	std::string getDisplayModeName() const override;

private:
	Palette palette_;
	DisplayMode display_mode_ = DisplayMode::Normal;

	VisualEntity entityFor(const Cell& cell) const;
	bool isHighlighted(VisualEntity entity) const;
	void printSymbol(VisualEntity entity, bool apply_highlighting) const;
	void renderLegend() const;
};
