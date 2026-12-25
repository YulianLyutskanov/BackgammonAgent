#include "PositionFeatures.h"
#include <algorithm>
using namespace std;

const uint8_t LAST_POINT = 24; // the farthest point on the board, a hit checker is behind it

// For a checker on this point: the sum of what each of the six dice loses. On 4 a 5 loses 1 and a 6 loses 2.
const uint8_t WASTED_SIXTHS[HOME_SIZE + 1] = { 0, 15, 10, 6, 3, 1, 0 };

PositionFeatures::PositionFeatures(const Position& position) {
	uint8_t farthest[2] = { position.farthestPoint(0), position.farthestPoint(1) };

	// Can a checker of one player still hit or block a checker of the other? If not, it is only a race.
	// Their point q is my point 25 - q, so my last checker still has to pass theirs while
	// farthest[0] > 25 - farthest[1], and this is the same condition for both players.
	bool canStillMeet = farthest[0] + farthest[1] > HIT_INDEX;

	for (uint8_t player = 0; player < 2; player++) {
		// The opponent moves towards my bigger numbers. Their last checker is on my point 25 - farthest:
		// it has passed everything up to there, and the points above it are still in front of it.
		uint8_t passedPoint = HIT_INDEX - farthest[!player];
		counts[player] = countFor(position, player, passedPoint, canStillMeet);
	}
}

// Goes over the board only once and counts everything on the way.
PositionFeatures::Counts PositionFeatures::countFor(const Position& position, uint8_t player, uint8_t passedPoint, bool canStillMeet) {
	const uint8_t* checkers = position.checkers[player];
	Counts result;
	result.hitCheckers = checkers[HIT_INDEX];
	result.finishedCheckers = checkers[FINISHED_INDEX];
	result.distanceToFinish = HIT_INDEX * checkers[HIT_INDEX];

	uint8_t wall = 0; // the wall that ends at this point
	for (uint8_t point = 1; point <= LAST_POINT; point++) {
		uint8_t count = checkers[point];
		bool isHome = point <= HOME_SIZE;
		result.distanceToFinish += point * count;

		if (count >= 2 && point > passedPoint) { // the opponent still has to pass it
			(isHome ? result.closedPointsInHome : result.closedPointsOutsideHome)++;
			wall++;
			result.longestWall = max(result.longestWall, wall);
		} else {
			wall = 0;
		}
		if (count == 1 && canStillMeet)
			result.stepsAtRisk += HIT_INDEX - point;

		if (isHome)
			result.wastedSixths += count * WASTED_SIXTHS[point];
		if (!canStillMeet && isHome && count > 0)
			result.occupiedHomePoints++;
		if (!canStillMeet && !isHome)
			result.checkersOutsideHome += count;
	}
	return result;
}

void PositionFeatures::differences(uint8_t player, int result[7]) const {
	const Counts& mine = counts[player];
	const Counts& theirs = counts[!player];
	result[0] = mine.distanceToFinish - theirs.distanceToFinish;
	result[1] = mine.stepsAtRisk - theirs.stepsAtRisk;
	result[2] = mine.closedPointsOutsideHome - theirs.closedPointsOutsideHome;
	result[3] = mine.closedPointsInHome - theirs.closedPointsInHome;
	result[4] = mine.longestWall - theirs.longestWall;
	result[5] = mine.hitCheckers - theirs.hitCheckers;
	result[6] = mine.finishedCheckers - theirs.finishedCheckers;
}
