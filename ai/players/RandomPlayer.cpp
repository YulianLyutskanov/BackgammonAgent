#include "RandomPlayer.h"
using namespace std;

RandomPlayer::RandomPlayer(mt19937& rng) : rng(rng) {
}

Turn RandomPlayer::chooseTurn(const Game& game) {
	const vector<Turn>& turns = game.getLegalTurns();
	return turns[rng() % turns.size()];
}
