#pragma once
#include "Position.h"
#include <cstdint>
#include <random>
#include <vector>

// One game between two players. It keeps the board, the dice and whose turn it is.
// It never reads input and never prints: a console, a UI or a tournament drives it from outside,
// repeating roll() and play() until isOver().
class Game {
	Position position;
	uint8_t currentPlayer;
	uint8_t die1 = 0; // 0 means that the dice are not rolled yet
	uint8_t die2 = 0;
	bool isFirstRoll = true;
	std::vector<Turn> legalTurns; // for the rolled dice, empty before the roll

public:
	explicit Game(uint8_t firstPlayer, const Position& start = Position::startingPosition());

	// Rolls for the current player. Returns false if it is not time to roll.
	bool roll(std::mt19937& rng);

	// The same ас, but with known dice: for tests and for replaying a game.
	bool setDice(uint8_t newDie1, uint8_t newDie2);

	// Ends the turn with this board and passes the dice to the other player.
	// Returns false and changes nothing if the board is not one of the legal turns.
	bool play(const Position& next);

	bool isRolled() const;
	bool isOver() const;
	uint8_t getWinner() const;   // only when the game is over
	bool isGammonWin() const;    // the loser has not finished a single checker

	const Position& getPosition() const;
	uint8_t getCurrentPlayer() const;
	uint8_t getDie1() const;
	uint8_t getDie2() const;
	const std::vector<Turn>& getLegalTurns() const;
};
