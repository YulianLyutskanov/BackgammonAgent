#pragma once
#include <cstdint>
#include <vector>

const uint8_t FINISHED_INDEX = 0; // checkers that left the game for good
const uint8_t HIT_INDEX = 25;     // checkers that were hit and must enter again
const uint8_t HOME_SIZE = 6;
const uint8_t CHECKERS_PER_PLAYER = 15;

struct Turn;

// Each player numbers the points from their own side: 1-6 is their home and they move from high to low.
// Point p of one player is point 25 - p of the other, so the same move code works for both.
struct Position {
	uint8_t checkers[2][26] = {}; // checkers[player][point]; the points are 1-24, plus FINISHED_INDEX and HIT_INDEX

	static Position startingPosition();

	bool operator==(const Position& other) const;

	bool hasWon(uint8_t player) const;

	// How many steps the player still needs to finish with all checkers (the "pip count" in backgammon).
	uint16_t distanceToFinish(uint8_t player) const;

	// The highest point where the player still has a checker.
	uint8_t farthestPoint(uint8_t player) const;

	// Can the player move one checker from this point with this die?
	bool canMove(uint8_t player, uint8_t from, uint8_t die) const;

	// Moves one checker. If the rules forbid it, returns false and changes nothing.
	bool move(uint8_t player, uint8_t from, uint8_t die);

	// All turns that lead to different positions.
	// If no move is possible, the only turn has no moves and keeps the same position.
	std::vector<Turn> legalTurns(uint8_t player, uint8_t die1, uint8_t die2) const;
};

// One checker moved with one die.
struct Move {
	uint8_t from;
	uint8_t die;
};

struct Turn {
	Position position;     // the board after the moves
	Move moves[4] = {};    // how to get there, in the order they are played
	uint8_t moveCount = 0; // up to 4 with a double
};
