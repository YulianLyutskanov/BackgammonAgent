#include "playGame.h"
#include <stdexcept>
using namespace std;

uint8_t playGame(Player& player0, Player& player1, uint8_t firstPlayer, mt19937& rng) {
	Player* players[2] = { &player0, &player1 };
	Game game(firstPlayer);
	while (!game.isOver()) {
		game.roll(rng);
		Turn turn = players[game.getCurrentPlayer()]->chooseTurn(game);
		if (!game.play(turn.position))
			throw logic_error("a player chose a forbidden turn"); // otherwise the game would never end
	}
	return game.getWinner();
}
