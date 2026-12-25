#include "../ai/games/playGame.h"
#include "../ai/players/RandomPlayer.h"
#include "TestHelpers.h"
#include <stdexcept>

void testEveryTurnIsEquallyLikely() {
	mt19937 rng(1);
	RandomPlayer player(rng);
	Game game(0);
	game.setDice(6, 5);

	const vector<Turn>& turns = game.getLegalTurns();
	vector<int> timesChosen(turns.size());
	for (int i = 0; i < 7000; i++) {
		Turn chosen = player.chooseTurn(game);
		for (size_t t = 0; t < turns.size(); t++) {
			if (turns[t].position == chosen.position)
				timesChosen[t]++;
		}
	}

	bool allGood = turns.size() == 7;
	for (int times : timesChosen) {
		if (times < 850 || times > 1150)
			allGood = false;
	}
	check(allGood, "random: 7 legal turns, 7000 choices, each is chosen about 1000 times");
}

void testNoLegalMoves() {
	mt19937 rng(1);
	RandomPlayer player(rng);
	Position closed = board({{HIT_INDEX, 1}, {10, 1}}, {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}});
	Game game(0, closed);
	game.setDice(3, 4);
	Turn chosen = player.chooseTurn(game);
	check(chosen.moveCount == 0 && chosen.position == closed, "random: chooses the empty turn when nothing can move");
}

// Counts the wins of player 0. The players take turns to go first.
int countWins(int games, int seed) {
	mt19937 rng(seed);
	RandomPlayer player0(rng), player1(rng);
	int wins = 0;
	for (int i = 0; i < games; i++) {
		if (playGame(player0, player1, i % 2, rng) == 0)
			wins++;
	}
	return wins;
}

void testEqualPlayers() {
	int wins = countWins(1000, 1);
	check(wins > 450 && wins < 550, "play game: random against random wins about half of 1000 games (" + to_string(wins) + ")");
	check(countWins(50, 7) == countWins(50, 7), "play game: the same seed gives the same results");
}

// Writes down its name and the side it is asked to play, for example "a0".
class Watcher : public Player {
	string name;
	vector<string>& log;

public:
	Watcher(const string& name, vector<string>& log) : name(name), log(log) {
	}

	Turn chooseTurn(const Game& game) override {
		log.push_back(name + to_string(game.getCurrentPlayer()));
		return game.getLegalTurns()[0];
	}
};

void testSides() {
	mt19937 rng(1);
	vector<string> log;
	Watcher a("a", log), b("b", log);
	playGame(a, b, 1, rng);

	bool allGood = true;
	for (size_t turn = 0; turn < log.size(); turn++) {
		if (log[turn] != (turn % 2 == 0 ? "b1" : "a0"))
			allGood = false;
	}
	check(allGood, "play game: player 1 goes first and everybody plays only their own side");
}

// Always takes a checker off the board, which is forbidden at the start.
class Cheater : public Player {
public:
	Turn chooseTurn(const Game& game) override {
		Turn turn = game.getLegalTurns()[0];
		turn.position.checkers[game.getCurrentPlayer()][24]--;
		return turn;
	}
};

void testCheater() {
	mt19937 rng(1);
	RandomPlayer honest(rng);
	Cheater cheater;
	bool isCaught = false;
	try {
		playGame(honest, cheater, 0, rng);
	} catch (const logic_error&) {
		isCaught = true;
	}
	check(isCaught, "play game: a forbidden turn stops the game with an error");
}

int main() {
	testEveryTurnIsEquallyLikely();
	testNoLegalMoves();
	testEqualPlayers();
	testSides();
	testCheater();
	return printResult();
}
