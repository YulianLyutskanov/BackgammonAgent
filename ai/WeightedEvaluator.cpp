#include "WeightedEvaluator.h"
#include "PositionFeatures.h"
using namespace std;

WeightedEvaluator::WeightedEvaluator(const vector<double>& weights) : weights(weights) {
}

double WeightedEvaluator::evaluate(const Position& position, uint8_t player) const {
	if (position.hasWon(player))
		return WIN_VALUE;

	vector<int> features = PositionFeatures(position).differences(player);
	double value = 0;
	for (size_t i = 0; i < weights.size(); i++) {
		value += weights[i] * features[i];
	}
	return value;
}
