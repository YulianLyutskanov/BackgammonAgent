#include "ExpectiminimaxPlayer.h"
#include <algorithm>
#include <cmath>
using namespace std;

struct RatedTurn {
	Turn turn;
	double value;
};

static bool hasHigherValue(const RatedTurn& a, const RatedTurn& b) {
	return a.value > b.value;
}

ExpectiminimaxPlayer::ExpectiminimaxPlayer(const Evaluator& evaluator, uint8_t depth, uint16_t maxTurns)
	: evaluator(evaluator), depth(depth), maxTurns(maxTurns) {
}

Turn ExpectiminimaxPlayer::chooseTurn(const Game& game) {
	if (game.getLegalTurns().size() == 1) // nothing to choose, so there is no need to search
		return game.getLegalTurns()[0];

	Turn bestTurn;
	double bestValue = -INFINITY;
	for (const Turn& turn : turnsToSearch(game)) {
		double value = valueAfterTurn(turn.position, game.getCurrentPlayer(), depth);
		if (value > bestValue) {
			bestValue = value;
			bestTurn = turn;
		}
	}
	return bestTurn;
}

vector<Turn> ExpectiminimaxPlayer::turnsToSearch(const Game& game) const {
	const vector<Turn>& legalTurns = game.getLegalTurns();
	if (legalTurns.size() <= maxTurns)
		return legalTurns;

	vector<RatedTurn> ratedTurns;
	for (const Turn& turn : legalTurns) {
		ratedTurns.push_back({ turn, valueAfterTurn(turn.position, game.getCurrentPlayer(), 1) });
	}
	stable_sort(ratedTurns.begin(), ratedTurns.end(), hasHigherValue); // stable: equal turns keep their order

	vector<Turn> bestTurns;
	for (uint16_t i = 0; i < maxTurns; i++) {
		bestTurns.push_back(ratedTurns[i].turn);
	}
	return bestTurns;
}

double ExpectiminimaxPlayer::valueAfterTurn(const Position& position, uint8_t player, uint8_t depth) const {
	if (depth <= 1 || position.hasWon(player)) // nobody answers after a won game
		return evaluator.evaluate(position, player);
	return -averageOverRolls(position, !player, depth - 1); // the opponent's gain is my loss
}

double ExpectiminimaxPlayer::averageOverRolls(const Position& position, uint8_t player, uint8_t depth) const {
	double sum = 0;
	for (uint8_t die1 = 1; die1 <= 6; die1++) {
		for (uint8_t die2 = die1; die2 <= 6; die2++) {
			uint8_t ways = die1 == die2 ? 1 : 2; // 3-5 and 5-3 are the same roll, so it comes twice as often
			sum += ways * bestTurnValue(position, player, die1, die2, depth);
		}
	}
	return sum / 36;
}

double ExpectiminimaxPlayer::bestTurnValue(const Position& position, uint8_t player, uint8_t die1, uint8_t die2, uint8_t depth) const {
	double best = -INFINITY;
	for (const Turn& turn : position.legalTurns(player, die1, die2)) {
		best = max(best, valueAfterTurn(turn.position, player, depth));
	}
	return best;
}
