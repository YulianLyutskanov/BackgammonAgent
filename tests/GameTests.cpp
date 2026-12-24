#include "../core/Game.h"
#include "TestHelpers.h"

void testNewGame() {
	Game game(1);
	check(game.getPosition() == Position::startingPosition() && game.getCurrentPlayer() == 1, "new game: starting board, the chosen player is first");
	check(!game.isRolled() && !game.isOver() && game.getLegalTurns().empty(), "new game: waits for a roll");
	check(!game.isGammonWin(), "new game: no gammon yet, although nobody has finished a checker");
	check(!game.play(game.getPosition()), "new game: nobody can play before the roll");
}

void testDice() {
	Game game(0);
	check(!game.setDice(0, 3) && !game.setDice(3, 7), "dice: only 1 to 6");
	check(!game.setDice(4, 4), "dice: the first roll cannot be a double");
	check(game.setDice(3, 1) && game.getDie1() == 3 && game.getDie2() == 1, "dice: 3 and 1 are accepted");
	check(!game.setDice(5, 2) && game.getDie1() == 3, "dice: no second roll in the same turn");

	game.play(game.getLegalTurns()[0].position);
	check(game.setDice(4, 4), "dice: later rolls can be a double");
}

void testRandomFirstRoll() {
	bool allGood = true;
	for (int seed = 0; seed < 200; seed++) {
		mt19937 rng(seed);
		Game game(0);
		if (!game.roll(rng) || game.getDie1() == game.getDie2())
			allGood = false;
	}
	check(allGood, "dice: 200 random first rolls, never a double");
}

// The way a person plays: moves checkers on a copy of the board, then offers the result to the game.
void testPlay() {
	Game game(0);
	game.setDice(3, 1);

	Position next = game.getPosition();
	next.move(0, 8, 3);
	check(!game.play(next), "play: half of the turn is refused");
	next.move(0, 13, 6);
	check(!game.play(next), "play: a die that was not rolled is refused");
	check(game.getPosition() == Position::startingPosition() && game.getCurrentPlayer() == 0 && game.isRolled(), "play: a refused turn changes nothing");

	next = game.getPosition();
	next.move(0, 8, 3);
	next.move(0, 6, 1);
	check(game.play(next) && game.getPosition() == next, "play: 8 to 5 and 6 to 5 with 3 and 1");
	check(game.getCurrentPlayer() == 1 && !game.isRolled(), "play: the other player is next and must roll");

	game.setDice(6, 5);
	game.play(game.getLegalTurns()[0].position);
	check(game.getCurrentPlayer() == 0, "play: then it is the first player again");
}

void testSkippedTurn() {
	Position closed = board({{HIT_INDEX, 1}, {10, 1}}, {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}});
	Game game(0, closed);
	game.setDice(3, 4);
	check(game.getLegalTurns().size() == 1 && game.getLegalTurns()[0].moveCount == 0, "skip: the only turn has no moves");
	check(game.play(closed) && game.getPosition() == closed && game.getCurrentPlayer() == 1, "skip: same board, the other player is next");
}

void testEndOfGame() {
	Game game(0, board({{1, 1}}, {{5, 1}}));
	game.setDice(2, 1);
	check(!game.isOver() && !game.isGammonWin(), "end: not over before the last checker");
	check(game.play(board({}, {{5, 1}})) && game.isOver() && game.getWinner() == 0, "end: player 0 wins");
	check(!game.isGammonWin(), "end: no gammon, the loser has finished checkers");
	check(!game.setDice(2, 1) && !game.play(game.getPosition()), "end: nothing can be played after the end");

	Game gammon(1, board({{6, 15}}, {{1, 1}}));
	gammon.setDice(2, 1);
	gammon.play(gammon.getLegalTurns()[0].position);
	check(gammon.isOver() && gammon.getWinner() == 1 && gammon.isGammonWin(), "end: player 1 wins with a gammon");
}

// Plays a game to the end, always with the first legal turn. Returns the number of turns, or 0 if something went wrong.
int playWholeGame(int seed, Position& end) {
	mt19937 rng(seed);
	Game game(0);
	int turns = 0;
	while (!game.isOver()) {
		uint8_t player = game.getCurrentPlayer();
		if (player != turns % 2 || !game.roll(rng) || !game.play(game.getLegalTurns()[0].position))
			return 0;
		turns++;
	}
	end = game.getPosition();
	return turns;
}

void testWholeGame() {
	Position end, sameEnd;
	int turns = playWholeGame(1, end);
	check(turns > 0, "whole game: the players alternate until someone wins");
	check(playWholeGame(1, sameEnd) == turns && sameEnd == end, "whole game: the same seed gives the same game");
}

int main() {
	testNewGame();
	testDice();
	testRandomFirstRoll();
	testPlay();
	testSkippedTurn();
	testEndOfGame();
	testWholeGame();
	return printResult();
}
