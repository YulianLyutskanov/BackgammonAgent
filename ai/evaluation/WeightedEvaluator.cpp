#include "WeightedEvaluator.h"
#include "PositionFeatures.h"
using namespace std;

WeightedEvaluator::WeightedEvaluator(const vector<double>& weights) : weights(weights) {
}

void WeightedEvaluator::getFeatures(const Position& position, uint8_t player, int features[MAX_FEATURES]) const {
	PositionFeatures(position).differences(player, features);
}

double WeightedEvaluator::evaluate(const Position& position, uint8_t player) const {
	if (position.hasWon(player))
		return WIN_VALUE;

	int features[MAX_FEATURES];
	getFeatures(position, player, features);
	double value = 0;
	for (size_t i = 0; i < weights.size(); i++) {
		value += weights[i] * features[i];
	}
	return value;
}
