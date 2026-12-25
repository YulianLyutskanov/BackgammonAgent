#include "BetaEvaluator.h"
#include "PositionFeatures.h"
using namespace std;

BetaEvaluator::BetaEvaluator(const vector<double>& weights) : WeightedEvaluator(weights) {
}

vector<int> BetaEvaluator::getFeatures(const Position& position, uint8_t player) const {
	PositionFeatures counts(position);
	uint8_t opponent = !player;
	vector<int> features = counts.differences(player);
	features[6] = counts.wastedSixths(player) - counts.wastedSixths(opponent); // x7
	features.push_back(counts.checkersOutsideHome(player) - counts.checkersOutsideHome(opponent));
	features.push_back(counts.occupiedHomePoints(player) - counts.occupiedHomePoints(opponent));
	return features;
}
