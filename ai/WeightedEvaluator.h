#pragma once
#include "Evaluator.h"
#include <vector>

// More than any unfinished board can get: with the manual weights the highest is 474.5.
const double WIN_VALUE = 1000;

// The seven features of the board, each multiplied by its weight and added together.
class WeightedEvaluator : public Evaluator {
	std::vector<double> weights; // for x1 to x7, in this order

public:
	explicit WeightedEvaluator(const std::vector<double>& weights);
	double evaluate(const Position& position, uint8_t player) const override;
};
