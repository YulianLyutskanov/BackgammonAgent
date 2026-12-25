#pragma once
#include "../../core/Position.h"
#include <cstdint>

// Describes a position with whole numbers. The evaluations judge a position by them.
//
//     PositionFeatures features(position);
//     features.stepsAtRisk(0);  // one count of one player
//     features.differences(0, x);  // x1 to x7 as player 0 sees them: mine minus theirs
//
// x1 to x7 are the features of Alpha Yuli. The last three counts are only for Beta Yuli, see BetaEvaluator.
//
// Every count is for one player, in the player's own numbering: 1-6 is home, a hit checker is on 25.
// All of them are made at once by the constructor, because the search judges about a thousand boards for every turn.
class PositionFeatures {
	// Everything that is counted for one player.
	struct Counts {
		uint16_t distanceToFinish = 0;
		uint16_t stepsAtRisk = 0;
		uint8_t closedPointsOutsideHome = 0;
		uint8_t closedPointsInHome = 0;
		uint8_t longestWall = 0;
		uint8_t hitCheckers = 0;
		uint8_t finishedCheckers = 0;
		uint8_t wastedSixths = 0;
		uint8_t checkersOutsideHome = 0;
		uint8_t occupiedHomePoints = 0;
	};
	Counts counts[2];

	static Counts countFor(const Position& position, uint8_t player, uint8_t passedPoint, bool canStillMeet);

public:
	explicit PositionFeatures(const Position& position);

	// x1: steps to finish with all checkers. A hit checker counts 25, a finished one 0.
	uint16_t distanceToFinish(uint8_t player) const { return counts[player].distanceToFinish; }

	// x2: steps to lose if all single checkers are hit. One on point p goes back to 25 and loses 25 - p.
	// Until it is a race, this includes the ones that the opponent has already passed: a hit brings the opponent
	// back behind them. 0 in a race. Checkers that are already hit do not count.
	uint16_t stepsAtRisk(uint8_t player) const { return counts[player].stepsAtRisk; }

	// x3: points 7-24 with two or more checkers that the opponent still has to pass.
	uint8_t closedPointsOutsideHome(uint8_t player) const { return counts[player].closedPointsOutsideHome; }

	// x4: the same for points 1-6.
	uint8_t closedPointsInHome(uint8_t player) const { return counts[player].closedPointsInHome; }

	// x5: the most points of x3 and x4 next to each other. An empty point or a single checker breaks the wall.
	uint8_t longestWall(uint8_t player) const { return counts[player].longestWall; }

	// x6: hit checkers that still have to enter.
	uint8_t hitCheckers(uint8_t player) const { return counts[player].hitCheckers; }

	// x7: checkers that already finished.
	uint8_t finishedCheckers(uint8_t player) const { return counts[player].finishedCheckers; }

	// Steps of the dice that will be lost when the checkers in home finish, in sixths of a step. A checker on 1
	// finishes with any die, but a 6 loses 5 steps. On average it loses (0+1+2+3+4+5)/6 steps, and one on 6 nothing.
	uint8_t wastedSixths(uint8_t player) const { return counts[player].wastedSixths; }

	// Checkers that are not home yet: nobody can finish before all of them are. 0 until it is a race,
	// because before that the checkers outside also block the opponent.
	uint8_t checkersOutsideHome(uint8_t player) const { return counts[player].checkersOutsideHome; }

	// Points 1-6 with at least one checker: a die that finds its point empty often takes no checker off.
	// 0 until it is a race.
	uint8_t occupiedHomePoints(uint8_t player) const { return counts[player].occupiedHomePoints; }

	// Writes x1 to x7 in this order, each as the count of the player minus the count of the opponent.
	void differences(uint8_t player, int result[7]) const;
};
