#include "../ai/evaluation/WeightedEvaluator.h"
#include "../ai/evaluation/manualWeights.h"
#include "TestHelpers.h"

// Checks the board for player 0 and then the same board with the sides exchanged for player 1.
void checkValue(const vector<Stack>& mine, const vector<Stack>& theirs, double expected, const string& name) {
	WeightedEvaluator evaluator(MANUAL_WEIGHTS);
	check(evaluator.evaluate(board(mine, theirs), 0) == expected && evaluator.evaluate(board(theirs, mine), 1) == expected, name);
}

const vector<Stack> START = {{24, 2}, {13, 5}, {8, 3}, {6, 5}};

// The expected numbers were counted by hand from x1 to x7 and the weights.
void testManualWeights() {
	checkValue(START, START, 0, "manual: the start is equal for both");
	checkValue({{20, 1}, {13, 4}, {8, 1}, {6, 4}, {5, 4}, {3, 1}}, {{18, 1}, {4, 4}, {3, 4}, {2, 3}, {1, 3}},
		-74.25, "manual: before a hit, -72 - 9.25 + 2 + 5");
	checkValue({{20, 1}, {13, 4}, {7, 1}, {6, 4}, {5, 4}, {3, 1}}, {{HIT_INDEX, 1}, {4, 4}, {3, 4}, {2, 3}, {1, 3}},
		-48.25, "manual: after the hit, -64 - 11.25 + 2 + 12 + 10 + 3");
	checkValue({{24, 2}, {13, 4}, {8, 4}, {6, 4}, {5, 1}}, START, 1, "manual: first turn 5-1 with one expensive single checker, 6 - 5");
	checkValue({{24, 1}, {23, 1}, {13, 4}, {8, 4}, {6, 5}}, START, 3.25, "manual: first turn 5-1 with two cheap ones, 6 - 0.75 - 2");
	checkValue({{8, 2}, {7, 2}, {6, 3}, {5, 3}, {4, 3}, {3, 2}}, {{23, 2}, {13, 5}, {8, 3}, {6, 5}}, 135, "manual: wall of six, 84 + 2 + 24 + 25");
	checkValue({{2, 1}, {1, 1}}, {{3, 2}}, 3, "manual: race, two checkers finished");
	checkValue({{1, 3}}, {{3, 2}}, -0.5, "manual: race, one checker finished, 3 - 3.5");
}

void testOppositeSides() {
	WeightedEvaluator evaluator(MANUAL_WEIGHTS);
	Position position = board({{8, 2}, {7, 2}, {6, 3}, {5, 3}, {4, 3}, {3, 2}}, {{23, 2}, {13, 5}, {8, 3}, {6, 5}});
	check(evaluator.evaluate(position, 0) == -evaluator.evaluate(position, 1), "sides: what is good for one is equally bad for the other");
}

void testWin() {
	checkValue({}, {{HIT_INDEX, 15}}, WIN_VALUE, "win: finished with all checkers");
	checkValue({}, {{1, 1}}, WIN_VALUE, "win: a close win is worth the same");
	checkValue({{1, 2}}, {{HIT_INDEX, 15}}, 474.5, "win: the best unfinished board is worth less");
}

void testOwnWeights() {
	WeightedEvaluator onlyFinished({0, 0, 0, 0, 0, 0, 2});
	check(onlyFinished.evaluate(board({{1, 3}}, {{3, 5}}), 0) == 4, "weights: every evaluator uses its own, 2 * (12 - 10)");
}

int main() {
	testManualWeights();
	testOppositeSides();
	testWin();
	testOwnWeights();
	return printResult();
}
