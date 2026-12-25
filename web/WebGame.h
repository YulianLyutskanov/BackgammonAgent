#pragma once
#include "../core/Game.h"
#include <cstdint>
#include <random>
#include <string>
#include <vector>

// Lets people play a Game one checker at a time, with undo, and describes everything on the screen as text.
// Game accepts only whole turns, so the unfinished turn is kept here. The page never decides what is allowed.
class WebGame {
	// The board after some of the moves of the turn, and the dice that are not played yet.
	struct Step {
		Position position;
		std::vector<uint8_t> diceLeft;
		int from = 0; // the move that led here, 0 at the start of the turn
		int to = 0;
	};

	// A finished turn, so that the game can be seen again after its end.
	struct PlayedTurn {
		uint8_t player;
		std::vector<Step> steps; // the first has the board before the turn and all dice, the last has the board after it
		double value;            // the board after it by the manual weights, positive is good for player 0
	};

	Game game;
	Game gameBeforeLastTurn; // with the dice of that turn
	std::mt19937 rng;
	std::vector<Step> steps; // the first is the start of the turn, the last is on the screen
	std::vector<PlayedTurn> history;

	void startTurn();
	bool canBecomeLegalTurn(const Step& step) const;
	bool tryMove(const Step& step, uint8_t from, uint8_t die, Step& result) const;

public:
	WebGame(int firstPlayer, unsigned seed, const Position& start = Position::startingPosition());

	bool roll();
	bool setDice(int die1, int die2); // for tests
	bool move(int from, int to);      // to = 0 takes the checker off the board
	bool undo();
	bool canEndTurn() const;
	bool endTurn();

	// Chooses a turn for the current player. Returns its moves as JSON, for example [[24,18],[13,8]].
	// The computer is "random", "alpha" or "beta". depth is how many turns the last two look at (see ExpectiminimaxPlayer).
	// It does not play them: the page passes them to move() one by one, so that people can follow.
	std::string chooseComputerTurn(const std::string& computer, int depth);

	// A separate game that stands before the last finished turn, with the same dice. This one does not change.
	// The person can show there what they would have played.
	WebGame copyBeforeLastTurn() const;

	const Position& getPosition() const; // with the moves of the unfinished turn
	std::string getState() const;        // JSON

	// The finished turns as JSON: [{"player":0,"dice":[5,1],"moves":[[13,8],[6,5]],"before":...,"after":...,"value":1}].
	// before and after are the checkers of both players, like in getState. A double has four dice.
	std::string getHistory() const;
};
