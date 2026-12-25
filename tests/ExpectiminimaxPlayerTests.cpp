#include "../ai/evaluation/WeightedEvaluator.h"
#include "../ai/evaluation/manualWeights.h"
#include "../ai/games/playGame.h"
#include "../ai/players/ExpectiminimaxPlayer.h"
#include "../ai/players/RandomPlayer.h"
#include "TestHelpers.h"
#include <cmath>

const WeightedEvaluator MANUAL(MANUAL_WEIGHTS);
const WeightedEvaluator ONLY_WINS({0, 0, 0, 0, 0, 0, 0});      // every unfinished board is worth 0
const WeightedEvaluator ONLY_DISTANCE({-1, 0, 0, 0, 0, 0, 0});

// I have just finished my turn, now the opponent rolls and answers. Checked for both players.
void checkValueAfterAnswer(const WeightedEvaluator& evaluator, const vector<Stack>& mine, const vector<Stack>& theirs, double expected, const string& name) {
	ExpectiminimaxPlayer player(evaluator, 2);
	double value0 = player.valueAfterTurn(board(mine, theirs), 0, 2);
	double value1 = player.valueAfterTurn(board(theirs, mine), 1, 2);
	check(abs(value0 - expected) < 1e-9 && abs(value1 - expected) < 1e-9, name);
}

// Which board does the agent choose? The checkers of the opponent stay where they are. Checked for both players.
void checkChoice(uint8_t depth, const vector<Stack>& mine, const vector<Stack>& theirs, uint8_t die1, uint8_t die2, const vector<Stack>& expected, const string& name) {
	ExpectiminimaxPlayer player(MANUAL, depth);
	Game game0(0, board(mine, theirs)), game1(1, board(theirs, mine));
	game0.setDice(die1, die2);
	game1.setDice(die1, die2);
	check(player.chooseTurn(game0).position == board(expected, theirs) && player.chooseTurn(game1).position == board(theirs, expected), name);
}

// The opponent wins with some of the 36 rolls, so I lose this part of 1000. A double is one roll, the others are two.
void testChances() {
	checkValueAfterAnswer(ONLY_WINS, {{2, 1}}, {{6, 1}}, -1000 * 27 / 36.0, "chance: 27 of 36 rolls finish a checker on 6");
	checkValueAfterAnswer(ONLY_WINS, {{2, 1}}, {{5, 1}}, -1000 * 31 / 36.0, "chance: 31 of 36 rolls finish a checker on 5");
	checkValueAfterAnswer(ONLY_WINS, {{2, 1}}, {{4, 1}}, -1000 * 34 / 36.0, "chance: 34 of 36 rolls finish a checker on 4");
	checkValueAfterAnswer(ONLY_WINS, {{2, 1}}, {{4, 3}}, -1000 * 3 / 36.0, "chance: three checkers on 4 need 4-4, 5-5 or 6-6");
	checkValueAfterAnswer(ONLY_DISTANCE, {{2, 1}}, {{20, 2}}, 40 - 49 / 6.0 - 2, "chance: the average roll is 8 1/6 steps");
}

void testOpponentAnswersWell() {
	checkValueAfterAnswer(ONLY_WINS, {{2, 1}}, {{3, 1}, {1, 1}}, -1000 * 34 / 36.0, "opponent: finds the only winning turn with 3-1");
	checkValueAfterAnswer(ONLY_WINS, {{HIT_INDEX, 1}}, {{6, 1}}, -1000 * 27 / 36.0, "opponent: my hit checker does not stop them");
}

void testOpponentCannotMove() {
	const vector<Stack> closedHome = {{8, 3}, {6, 2}, {5, 2}, {4, 2}, {3, 2}, {2, 2}, {1, 2}};
	const vector<Stack> hit = {{HIT_INDEX, 1}, {13, 4}, {8, 5}, {6, 5}};
	checkValueAfterAnswer(MANUAL, closedHome, hit, MANUAL.evaluate(board(closedHome, hit), 0), "blocked: nothing changes when no roll can be played");
}

void testWin() {
	checkValueAfterAnswer(MANUAL, {}, {{1, 1}}, WIN_VALUE, "win: nobody answers after a won game");
	for (uint8_t depth = 1; depth <= 3; depth++) {
		checkChoice(depth, {{3, 1}, {1, 1}}, {{1, 1}}, 3, 1, {}, "win: finishes the game instead of moving inside home, depth " + to_string(depth));
	}
}

void testDepthOne() {
	checkChoice(1, {{2, 2}, {1, 2}}, {{3, 2}}, 2, 1, {{2, 1}, {1, 1}}, "depth 1: finishes two checkers instead of one");
	checkChoice(1, {{11, 2}, {8, 1}, {6, 2}, {4, 2}}, {{18, 1}, {2, 2}, {1, 2}}, 6, 5, {{8, 1}, {6, 3}, {5, 1}, {4, 2}},
		"depth 1: does not see that 11 rolls hit the checker on 8");
}

void testDepthTwo() {
	checkChoice(2, {{2, 2}, {1, 2}}, {{3, 2}}, 2, 1, {{2, 1}, {1, 1}}, "depth 2: finishes two checkers instead of one");
	checkChoice(2, {{11, 2}, {8, 1}, {6, 2}, {4, 2}}, {{18, 1}, {2, 2}, {1, 2}}, 6, 5, {{11, 2}, {6, 1}, {4, 2}, {2, 1}, {1, 1}},
		"depth 2: sees it and leaves nothing to hit");
}

void testNoLegalMoves() {
	const vector<Stack> mine = {{HIT_INDEX, 1}, {10, 1}};
	const vector<Stack> theirs = {{6, 2}, {5, 2}, {4, 2}, {3, 2}, {2, 2}, {1, 2}};
	checkChoice(2, mine, theirs, 3, 4, mine, "no moves: keeps the same board");
}

// The players take turns to go first.
void testBeatsRandom(uint8_t depth, int games, int atLeast) {
	mt19937 rng(1);
	ExpectiminimaxPlayer agent(MANUAL, depth);
	RandomPlayer random(rng);
	int wins = 0;
	for (int i = 0; i < games; i++) {
		if (playGame(agent, random, i % 2, rng) == 0)
			wins++;
	}
	check(wins >= atLeast, "random: depth " + to_string(depth) + " wins " + to_string(wins) + " of " + to_string(games) + " games");
}

int main() {
	testChances();
	testOpponentAnswersWell();
	testOpponentCannotMove();
	testWin();
	testDepthOne();
	testDepthTwo();
	testNoLegalMoves();
	testBeatsRandom(1, 1000, 950);
	testBeatsRandom(2, 50, 45);
	return printResult();
}
