#pragma once
#include <cstdint>

const uint8_t FINISHED_INDEX = 0; // checkers that left the game for good
const uint8_t HIT_INDEX = 25;     // checkers that were hit and must enter again

// Each player numbers the points from their own side: 1-6 is their home and they move from high to low.
// Point p of one player is point 25 - p of the other, so the same move code works for both.
struct Position {
	uint8_t checkers[2][26] = {}; // checkers[player][point]; the points are 1-24, plus FINISHED_INDEX and HIT_INDEX

	// How many steps the player still needs to finish with all checkers (the "pip count" in backgammon).
	uint16_t distanceToFinish(uint8_t player) const;
};

Position startingPosition();
