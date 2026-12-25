#pragma once
#include "WeightedEvaluator.h"

// The evaluation of Beta Yuli. It adds up features and weights in the same way as the one of Alpha Yuli,
// but it knows more about the end of the game:
//     x1 to x6   the same
//     x7         wasted steps (wastedSixths) in place of the finished checkers
//     x8         checkers outside home, only in a race
//     x9         occupied points in home, only in a race
class BetaEvaluator : public WeightedEvaluator {
protected:
	void getFeatures(const Position& position, uint8_t player, int features[MAX_FEATURES]) const override;

public:
	explicit BetaEvaluator(const std::vector<double>& weights);
};
