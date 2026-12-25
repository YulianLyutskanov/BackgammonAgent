#include "BetaEvaluator.h"
#include "PositionFeatures.h"
using namespace std;

BetaEvaluator::BetaEvaluator(const vector<double>& weights) : WeightedEvaluator(weights) {
}

void BetaEvaluator::getFeatures(const Position& position, uint8_t player, int features[MAX_FEATURES]) const {
	PositionFeatures counts(position);
	uint8_t opponent = !player;
	counts.differences(player, features);
	features[6] = counts.wastedSixths(player) - counts.wastedSixths(opponent); // x7
	features[7] = counts.checkersOutsideHome(player) - counts.checkersOutsideHome(opponent); // x8
	features[8] = counts.occupiedHomePoints(player) - counts.occupiedHomePoints(opponent);   // x9
}
