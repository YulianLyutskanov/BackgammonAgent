#include "../web/WebGame.h"
#include "TestHelpers.h"

bool has(const WebGame& game, const string& text) {
	return game.getState().find(text) != string::npos;
}

void testMoveByMove() {
	WebGame game(0, 1);
	check(!game.move(8, 5) && !game.endTurn() && !game.undo(), "move: nothing is allowed before the roll");
	game.setDice(3, 1);
	check(!game.move(8, 6) && !game.move(6, 1) && !game.move(10, 7) && !game.move(-1, 0) && !game.move(256 + 8, 5), "move: wrong moves are refused");
	check(has(game, "\"canUndo\":false"), "move: nothing to undo before the first move");
	check(game.move(8, 5) && has(game, "\"diceLeft\":[1]") && has(game, "\"canUndo\":true"), "move: 8 to 5 uses the 3");
	check(game.getPosition().checkers[0][5] == 1 && game.getPosition().checkers[0][8] == 2, "move: the board shows the unfinished turn");
	check(!game.canEndTurn() && !game.endTurn(), "move: the turn cannot end with a die left to play");
	check(game.move(6, 5) && game.canEndTurn() && has(game, "\"moves\":[]"), "move: 6 to 5 uses the 1 and the turn can end");
	check(game.endTurn() && has(game, "\"currentPlayer\":1") && has(game, "\"dice\":[]"), "move: the other player is next and must roll");
}

void testUndo() {
	WebGame game(1, 1);
	game.setDice(6, 5);
	game.move(24, 18);
	game.move(18, 13);
	check(game.undo() && game.undo() && !game.undo(), "undo: both moves, then nothing is left");
	check(game.getPosition() == Position::startingPosition() && has(game, "\"diceLeft\":[6,5]"), "undo: the board and the dice are back");
}

void testLargerDie() {
	WebGame game(0, 1, board({{15, 1}, {3, 6}, {2, 5}, {1, 3}}, {{19, 4}, {2, 10}, {1, 1}}));
	game.setDice(6, 3);
	check(has(game, "\"moves\":[[15,9]]"), "forced: only one die fits, so only the 6 is offered");
	check(!game.move(15, 12) && game.move(15, 9) && game.endTurn(), "forced: the 3 is refused, the 6 ends the turn");
}

void testOnlyOneOrder() {
	// The 2 cannot be first: 10 to 8 and 3 to 1 are blocked. After 10 to 6 with the 4, 6 to 4 is free.
	WebGame game(0, 1, board({{10, 1}, {3, 1}}, {{17, 2}, {24, 2}}));
	game.setDice(2, 4);
	check(has(game, "\"moves\":[[10,6]]"), "forced: only the first move that lets both dice be played is offered");
}

void testDouble() {
	WebGame game(0, 1, board({{20, 4}}, {{24, 15}}));
	game.setDice(5, 3);
	game.move(20, 15);
	game.move(20, 17);
	game.endTurn();
	game.setDice(1, 1);
	check(has(game, "\"dice\":[1,1,1,1]"), "double: four dice");
}

void testSkippedTurn() {
	WebGame game(0, 1, board({{HIT_INDEX, 1}, {10, 1}}, {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}}));
	game.setDice(3, 4);
	check(has(game, "\"moves\":[]") && game.canEndTurn(), "skip: no moves, but the turn can end");
	check(game.endTurn() && has(game, "\"currentPlayer\":1"), "skip: the other player is next");
}

void testEnd() {
	WebGame game(0, 1, board({{2, 1}}, {{6, 15}}));
	game.setDice(6, 5);
	check(game.move(2, 0) && has(game, "\"winner\":0") && has(game, "\"isGammon\":true"), "end: the last checker ends the game, with a gammon");
	check(!game.roll() && !game.undo() && !game.move(1, 0), "end: nothing can be played after the end");
}

// Plays with whatever the page would offer, always the first or always the last offered move.
bool playsToTheEnd(int seed, bool first) {
	WebGame game(seed % 2, seed);
	for (int turn = 0; turn < 5000; turn++) {
		if (!game.roll())
			return has(game, "\"winner\":0") || has(game, "\"winner\":1");
		while (true) {
			string state = game.getState();
			size_t start = state.find("\"moves\":[") + 9;
			if (state[start] == ']' || has(game, "\"dice\":[]"))
				break;
			size_t end = state.find("]]", start);
			size_t open = first ? start : state.rfind('[', end);
			size_t comma = state.find(',', open);
			if (!game.move(stoi(state.substr(open + 1)), stoi(state.substr(comma + 1))))
				return false; // an offered move was refused
		}
		if (!has(game, "\"dice\":[]") && !game.endTurn())
			return false; // no moves are offered, but the turn cannot end
	}
	return false;
}

void testWholeGames() {
	bool allGood = true;
	for (int seed = 0; seed < 20; seed++) {
		if (!playsToTheEnd(seed, true) || !playsToTheEnd(seed, false))
			allGood = false;
	}
	check(allGood, "whole games: 40 games, every offered move is accepted and nobody gets stuck");
}

// Plays the computer's moves one by one, like the page does, for both sides.
bool computerPlaysToTheEnd(int seed, int depth) {
	WebGame game(seed % 2, seed);
	while (game.roll()) {
		string moves = game.chooseComputerTurn(depth);
		for (size_t open = moves.find('[', 1); open != string::npos; open = moves.find('[', open + 1)) {
			if (!game.move(stoi(moves.substr(open + 1)), stoi(moves.substr(moves.find(',', open) + 1))))
				return false; // a move of the computer was refused
		}
		if (has(game, "\"winner\":null") && !game.endTurn())
			return false; // the moves are not a whole turn
	}
	return !has(game, "\"winner\":null");
}

void testComputerGames(int depth, int games) {
	bool allGood = true;
	for (int seed = 0; seed < games; seed++) {
		if (!computerPlaysToTheEnd(seed, depth))
			allGood = false;
	}
	check(allGood, "computer: depth " + to_string(depth) + ", " + to_string(games) + " games, all its moves are accepted and are whole turns");
}

void testComputerDepth() {
	check(WebGame(0, 1).chooseComputerTurn(2) == "[]", "computer: chooses nothing before the roll");
	// The opponent waits on my point 7. Only depth 2 sees that a checker left on 8 can be hit.
	WebGame game(0, 1, board({{11, 2}, {8, 1}, {6, 2}, {4, 2}}, {{18, 1}, {2, 2}, {1, 2}}));
	game.setDice(6, 5);
	check(game.chooseComputerTurn(1) == "[[11,5],[11,6]]", "computer: depth 1 leaves the checker on 8");
	check(game.chooseComputerTurn(2) == "[[8,2],[6,1]]", "computer: depth 2 moves it away");
}

int main() {
	testMoveByMove();
	testUndo();
	testLargerDie();
	testOnlyOneOrder();
	testDouble();
	testSkippedTurn();
	testEnd();
	testWholeGames();
	testComputerDepth();
	testComputerGames(0, 50);
	testComputerGames(1, 50);
	testComputerGames(2, 10);
	return printResult();
}
