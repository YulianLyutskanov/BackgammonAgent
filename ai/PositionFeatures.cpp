#include "PositionFeatures.h"
#include <algorithm>
using namespace std;

const uint8_t LAST_POINT = 24; // the farthest point on the board, a hit checker is behind it

PositionFeatures::PositionFeatures(const Position& position)
	: position(position), farthest{ position.farthestPoint(0), position.farthestPoint(1) } {
}

// Their point q is my point 25 - q. My last checker still has to pass theirs while
// farthest[0] > 25 - farthest[1], and this is the same condition for both players.
bool PositionFeatures::canStillMeet() const {
	return farthest[0] + farthest[1] > HIT_INDEX;
}

// The opponent moves towards my bigger numbers. Their last checker is on my point 25 - farthest,
// so everything above it is still in front of them.
bool PositionFeatures::blocksOpponent(uint8_t player, uint8_t point) const {
	return position.checkers[player][point] >= 2 && point > HIT_INDEX - farthest[!player];
}

uint8_t PositionFeatures::countBlockingPoints(uint8_t player, uint8_t first, uint8_t last) const {
	uint8_t count = 0;
	for (uint8_t point = first; point <= last; point++) {
		if (blocksOpponent(player, point))
			count++;
	}
	return count;
}

uint16_t PositionFeatures::distanceToFinish(uint8_t player) const {
	return position.distanceToFinish(player);
}

uint16_t PositionFeatures::stepsAtRisk(uint8_t player) const {
	if (!canStillMeet())
		return 0;

	uint16_t steps = 0;
	for (uint8_t point = 1; point <= LAST_POINT; point++) {
		if (position.checkers[player][point] == 1)
			steps += HIT_INDEX - point;
	}
	return steps;
}

uint8_t PositionFeatures::closedPointsOutsideHome(uint8_t player) const {
	return countBlockingPoints(player, HOME_SIZE + 1, LAST_POINT);
}

uint8_t PositionFeatures::closedPointsInHome(uint8_t player) const {
	return countBlockingPoints(player, 1, HOME_SIZE);
}

uint8_t PositionFeatures::longestWall(uint8_t player) const {
	uint8_t longest = 0;
	uint8_t current = 0; // the wall that ends at this point
	for (uint8_t point = 1; point <= LAST_POINT; point++) {
		current = blocksOpponent(player, point) ? current + 1 : 0;
		longest = max(longest, current);
	}
	return longest;
}

uint8_t PositionFeatures::hitCheckers(uint8_t player) const {
	return position.checkers[player][HIT_INDEX];
}

uint8_t PositionFeatures::finishedCheckers(uint8_t player) const {
	return position.checkers[player][FINISHED_INDEX];
}

vector<int> PositionFeatures::differences(uint8_t player) const {
	uint8_t opponent = !player;
	return {
		distanceToFinish(player) - distanceToFinish(opponent),
		stepsAtRisk(player) - stepsAtRisk(opponent),
		closedPointsOutsideHome(player) - closedPointsOutsideHome(opponent),
		closedPointsInHome(player) - closedPointsInHome(opponent),
		longestWall(player) - longestWall(opponent),
		hitCheckers(player) - hitCheckers(opponent),
		finishedCheckers(player) - finishedCheckers(opponent),
	};
}
