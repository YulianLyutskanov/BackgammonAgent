#pragma once
#include "Evaluator.h"
#include <vector>

// More than any unfinished board can get: the highest is 474.5 for Alpha Yuli and 433.3 for Beta Yuli.
const double WIN_VALUE = 1000;

const int MAX_FEATURES = 9;

// The features of the board, each multiplied by its weight and added together.
class WeightedEvaluator : public Evaluator {
	std::vector<double> weights; // one for every feature, in the same order

protected:
	// The numbers that the weights multiply, here x1 to x7. An evaluator with other features changes only this.
	// They go into a plain array: a new vector for every board would take a third of the time.
	virtual void getFeatures(const Position& position, uint8_t player, int features[MAX_FEATURES]) const;

public:
	explicit WeightedEvaluator(const std::vector<double>& weights);
	double evaluate(const Position& position, uint8_t player) const override;
};
