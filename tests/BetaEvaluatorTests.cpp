#include "../ai/evaluation/BetaEvaluator.h"
#include "../ai/evaluation/betaWeights.h"
#include "../ai/evaluation/manualWeights.h"
#include "TestHelpers.h"
#include <cmath>

const vector<Stack> START = {{24, 2}, {13, 5}, {8, 3}, {6, 5}};

double alphaValue(const vector<Stack>& mine, const vector<Stack>& theirs) {
	return WeightedEvaluator(MANUAL_WEIGHTS).evaluate(board(mine, theirs), 0);
}

double betaValue(const vector<Stack>& mine, const vector<Stack>& theirs) {
	return BetaEvaluator(BETA_WEIGHTS).evaluate(board(mine, theirs), 0);
}

// Sixths are not exact in a double, so the last digits may differ.
bool isSame(double a, double b) {
	return abs(a - b) < 0.000001;
}

// Checks the board for player 0 and then the same board with the sides exchanged for player 1.
void checkValue(const vector<Stack>& mine, const vector<Stack>& theirs, double expected, const string& name) {
	double asPlayer1 = BetaEvaluator(BETA_WEIGHTS).evaluate(board(theirs, mine), 1);
	check(isSame(betaValue(mine, theirs), expected) && isSame(asPlayer1, expected), name);
}

// The expected numbers were counted by hand.
void testNewFeatures() {
	checkValue(START, START, 0, "beta: the start is equal for both");
	checkValue({{24, 1}, {23, 1}, {13, 4}, {8, 4}, {6, 5}}, START, 3.25, "beta: the same as Alpha while x7, x8 and x9 are 0");
	checkValue({{1, 1}}, {{2, 1}}, 1.0 / 6, "beta: a checker on 1 costs 3.5 steps, one on 2 costs a sixth more");
	checkValue({{1, 3}}, {{3, 2}}, -2.5, "beta: 3 steps ahead, but 7.5 - 2 wasted");
	checkValue({{7, 1}}, {{6, 1}}, -3, "beta: one step behind, one checker outside, one occupied point less");
	checkValue({{3, 1}, {1, 1}}, {{2, 2}}, 1 - 1.0 / 6, "beta: one occupied point more, a sixth more wasted");
}

void testWin() {
	checkValue({}, {{HIT_INDEX, 15}}, WIN_VALUE, "win: worth the same as for Alpha");
	checkValue({{5, 2}, {4, 2}, {3, 2}, {2, 2}, {1, 2}}, {{HIT_INDEX, 15}}, 345 + 30 + 25 + 45 - 70.0 / 6, "win: the best unfinished board is worth less");
}

// Boards after two turns with the same dice, from games against Alpha. When both were played to the end many times,
// the second one won more often. Alpha prefers the first one or cannot tell them apart.
void testTurnsThatAlphaGetsWrong() {
	const vector<Stack> theirs = {{11, 2}, {8, 2}, {7, 2}, {6, 3}, {4, 2}, {3, 2}, {2, 2}};
	const vector<Stack> buried = {{16, 2}, {13, 3}, {3, 2}, {2, 8}}; // 4-4: 20/16 twice and 6/2 twice
	const vector<Stack> useful = {{16, 2}, {13, 1}, {9, 2}, {6, 2}, {3, 2}, {2, 6}}; // 20/16 twice and 13/9 twice
	check(alphaValue(buried, theirs) == -5 && alphaValue(useful, theirs) == -8, "wasted steps: Alpha buries two checkers on 2");
	check(isSame(betaValue(buried, theirs), -14) && isSame(betaValue(useful, theirs), -14 + 2.0 / 6), "wasted steps: Beta does not");

	const vector<Stack> twoOutside = {{9, 1}, {7, 1}, {4, 3}, {3, 3}, {1, 7}}; // 3-1: 10/7 and 10/9
	const vector<Stack> oneOutside = {{10, 1}, {6, 1}, {4, 3}, {3, 3}, {1, 7}}; // 10/6 with one checker
	check(alphaValue(twoOutside, {{8, 1}}) == alphaValue(oneOutside, {{8, 1}}), "checkers outside: equal for Alpha");
	check(isSame(betaValue(oneOutside, {{8, 1}}) - betaValue(twoOutside, {{8, 1}}), 2), "checkers outside: Beta brings one home, and on an empty point");

	const vector<Stack> twoPoints = {{3, 4}, {2, 9}}; // 3-1: 3/off and 3/2
	const vector<Stack> threePoints = {{3, 5}, {2, 7}, {1, 1}}; // 3/off and 2/1
	check(alphaValue(twoPoints, {{6, 3}}) == alphaValue(threePoints, {{6, 3}}), "occupied points: equal for Alpha");
	check(isSame(betaValue(threePoints, {{6, 3}}) - betaValue(twoPoints, {{6, 3}}), 1 - 1.0 / 6), "occupied points: Beta takes one more point");
}

int main() {
	testNewFeatures();
	testWin();
	testTurnsThatAlphaGetsWrong();
	return printResult();
}
