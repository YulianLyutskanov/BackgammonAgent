#include "Position.h"
#include <algorithm>
#include <cstring>
using namespace std;

// The same point, numbered from the other player's side.
static uint8_t opponentPoint(uint8_t point) {
	return 25 - point;
}

bool Position::operator==(const Position& other) const {
	return memcmp(checkers, other.checkers, sizeof(checkers)) == 0;
}

bool Position::hasWon(uint8_t player) const {
	return checkers[player][FINISHED_INDEX] == CHECKERS_PER_PLAYER;
}

uint16_t Position::distanceToFinish(uint8_t player) const {
	uint16_t distance = 0;
	for (uint8_t point = 1; point <= HIT_INDEX; point++) {
		distance += point * checkers[player][point];
	}
	return distance;
}

uint8_t Position::farthestPoint(uint8_t player) const {
	uint8_t point = HIT_INDEX;
	while (point > FINISHED_INDEX && checkers[player][point] == 0) {
		point--;
	}
	return point;
}

bool Position::canMove(uint8_t player, uint8_t from, uint8_t die) const {
	if (from == FINISHED_INDEX || from > HIT_INDEX || checkers[player][from] == 0)
		return false;

	if (from != HIT_INDEX && checkers[player][HIT_INDEX] > 0) // a hit checker must enter first
		return false;

	if (from > die) // stays on the board: two or more opponent checkers block the point
		return checkers[!player][opponentPoint(from - die)] < 2;

	// Leaves the game: all checkers must be home. A die bigger than needed works only for the farthest checker.
	uint8_t farthest = farthestPoint(player);
	return farthest <= HOME_SIZE && (from == die || from == farthest);
}

bool Position::move(uint8_t player, uint8_t from, uint8_t die) {
	if (!canMove(player, from, die))
		return false;

	checkers[player][from]--;

	if (from <= die) { // Leaves the game
		checkers[player][FINISHED_INDEX]++;
		return true;
	}

	uint8_t to = from - die;
	checkers[player][to]++;
	uint8_t& opponentCheckers = checkers[!player][opponentPoint(to)];
	
	if (opponentCheckers == 1) { // a single checker is hit
		opponentCheckers = 0;
		checkers[!player][HIT_INDEX]++;
	}
	return true;
}

// Finds where the player can end up if the dice are played in this order.
// The rules demand to play as many dice as possible, so shorter turns are thrown away.
struct TurnSearch {
	uint8_t player;
	vector<uint8_t> dice;
	uint8_t mostMoves = 0;
	vector<Turn> results = {};

	// Continues an unfinished turn with the next die, trying the checkers from startPoint down.
	// The order of the checkers does not change the result, so we only go from the back to the front.
	void play(const Turn& turn, uint8_t startPoint) {
		bool moved = false;
		if (turn.moveCount < dice.size()) {
			uint8_t die = dice[turn.moveCount];
			for (uint8_t from = startPoint; from >= 1; from--) {
				if (!turn.position.canMove(player, from, die)) // before the copy: most of the moves are impossible
					continue;
				Turn next = turn;
				next.position.move(player, from, die);
				next.moves[next.moveCount++] = { from, die };
				moved = true;
				play(next, from);
			}
		}
		if (!moved)
			finishTurn(turn);
	}

	void finishTurn(const Turn& turn) {
		if (turn.moveCount > mostMoves) { // a longer turn makes all the shorter ones illegal
			mostMoves = turn.moveCount;
			results.clear();
		}
		if (turn.moveCount == mostMoves)
			addIfNew(turn);
	}

	// Different moves often lead to the same position, we need it only once.
	void addIfNew(const Turn& turn) {
		for (const Turn& result : results) {
			if (result.position == turn.position)
				return;
		}
		results.push_back(turn);
	}
};

vector<Turn> Position::legalTurns(uint8_t player, uint8_t die1, uint8_t die2) const {
	Turn start = { *this };
	if (die1 == die2) {
		TurnSearch search = { player, { die1, die1, die1, die1 } };
		search.play(start, HIT_INDEX);
		return search.results;
	}

	TurnSearch largerFirst = { player, { max(die1, die2), min(die1, die2) } };
	TurnSearch smallerFirst = { player, { min(die1, die2), max(die1, die2) } };
	largerFirst.play(start, HIT_INDEX);
	smallerFirst.play(start, HIT_INDEX);

	if (smallerFirst.mostMoves > largerFirst.mostMoves) //if we can play legally more moves, we must do it
		return smallerFirst.results;
	if (smallerFirst.mostMoves == 2) { // both orders play both dice
		for (const Turn& turn : smallerFirst.results) {
			largerFirst.addIfNew(turn);
		}
	}
	return largerFirst.results; // if only one die can be played, it must be the larger one
}

Position Position::startingPosition() {
	Position position;
	for (uint8_t player = 0; player < 2; player++) {
		position.checkers[player][24] = 2;
		position.checkers[player][13] = 5;
		position.checkers[player][8] = 3;
		position.checkers[player][6] = 5;
	}
	return position;
}
