#include "OutsidePlayer.h"
#include <iostream>
#include <stdexcept>
using namespace std;

// The way Open Sage writes a board: points 1-24 from the side of the player, own checkers are positive and the
// opponent's are negative. The hit checkers are at both ends: the opponent's first, the player's last.
static void writeBoard(const Position& position, uint8_t player) {
	const uint8_t* mine = position.checkers[player];
	const uint8_t* theirs = position.checkers[!player];
	cout << " " << (int)theirs[HIT_INDEX];
	for (uint8_t point = 1; point < HIT_INDEX; point++) {
		cout << " " << mine[point] - theirs[HIT_INDEX - point];
	}
	cout << " " << (int)mine[HIT_INDEX];
}

Turn OutsidePlayer::chooseTurn(const Game& game) {
	const vector<Turn>& turns = game.getLegalTurns();
	if (turns.size() == 1)
		return turns[0];

	uint8_t player = game.getCurrentPlayer();
	cout << (int)game.getDie1() << " " << (int)game.getDie2();
	writeBoard(game.getPosition(), player);
	for (const Turn& turn : turns) {
		writeBoard(turn.position, player);
	}
	cout << endl;

	size_t choice;
	if (!(cin >> choice) || choice >= turns.size())
		throw runtime_error("the other program did not choose a legal turn");
	return turns[choice];
}
