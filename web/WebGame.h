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
	};

	Game game;
	std::mt19937 rng;
	std::vector<Step> steps; // the first is the start of the turn, the last is on the screen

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
	// depth is how many turns the computer looks at (see ExpectiminimaxPlayer), 0 means that it plays randomly.
	// It does not play them: the page passes them to move() one by one, so that people can follow.
	std::string chooseComputerTurn(int depth);

	const Position& getPosition() const; // with the moves of the unfinished turn
	std::string getState() const;        // JSON
};
