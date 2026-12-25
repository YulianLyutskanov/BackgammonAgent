#include "../ai/evaluation/PositionFeatures.h"
#include "TestHelpers.h"

const vector<Stack> START = {{24, 2}, {13, 5}, {8, 3}, {6, 5}};

// In the order in which countAll returns them.
enum Feature { DISTANCE, RISK, OUTSIDE_HOME, IN_HOME, WALL, HIT, FINISHED, WASTED, NOT_HOME, OCCUPIED };

vector<int> countAll(const Position& position, int player) {
	PositionFeatures features(position);
	return {
		features.distanceToFinish(player),
		features.stepsAtRisk(player),
		features.closedPointsOutsideHome(player),
		features.closedPointsInHome(player),
		features.longestWall(player),
		features.hitCheckers(player),
		features.finishedCheckers(player),
		features.wastedSixths(player),
		features.checkersOutsideHome(player),
		features.occupiedHomePoints(player),
	};
}

// Protects from mistakes in the tests themselves: the two players can never share a point.
bool isPossible(const Position& position) {
	for (int point = 1; point < HIT_INDEX; point++) {
		if (position.checkers[0][point] > 0 && position.checkers[1][25 - point] > 0)
			return false;
	}
	return position.checkers[0][FINISHED_INDEX] <= CHECKERS_PER_PLAYER && position.checkers[1][FINISHED_INDEX] <= CHECKERS_PER_PLAYER;
}

// Checks one count of "me", first as player 0 and then on the same board as player 1.
void checkCount(Feature feature, const vector<Stack>& mine, const vector<Stack>& theirs, int expected, const string& name) {
	Position position = board(mine, theirs);
	int asPlayer0 = countAll(position, 0)[feature];
	int asPlayer1 = countAll(board(theirs, mine), 1)[feature];
	check(isPossible(position) && asPlayer0 == expected && asPlayer1 == expected, name + " = " + to_string(asPlayer0));
}

void testDistanceToFinish() {
	checkCount(DISTANCE, START, START, 167, "distance: start");
	checkCount(DISTANCE, {{1, 1}}, {}, 1, "distance: one checker on 1");
	checkCount(DISTANCE, {{24, 1}}, {}, 24, "distance: one checker on 24");
	checkCount(DISTANCE, {{6, 3}}, {}, 18, "distance: every checker of a stack counts");
	checkCount(DISTANCE, {{HIT_INDEX, 1}}, {}, 25, "distance: a hit checker needs 25");
	checkCount(DISTANCE, {{2, 1}, {1, 1}}, {}, 3, "distance: 13 finished checkers add nothing");
	checkCount(DISTANCE, {}, {{3, 2}}, 0, "distance: everything is finished");
	checkCount(DISTANCE, {{HIT_INDEX, 1}, {13, 4}, {8, 3}, {6, 4}, {5, 3}}, START, 140, "distance: hit checker and the rest together");
	checkCount(DISTANCE, {{HIT_INDEX, 1}, {13, 4}, {8, 3}, {6, 4}, {5, 3}}, {{HIT_INDEX, 2}, {1, 1}}, 140, "distance: same with another opponent");
	checkCount(DISTANCE, {{HIT_INDEX, 15}}, {{1, 2}}, 375, "distance: the biggest possible");
}

void testStepsAtRisk() {
	checkCount(RISK, START, START, 0, "risk: no single checkers at the start");
	checkCount(RISK, {{24, 1}}, {{HIT_INDEX, 1}}, 1, "risk: a single checker on 24 loses 1");
	checkCount(RISK, {{1, 1}}, {{HIT_INDEX, 1}}, 24, "risk: a single checker on 1 loses 24");
	checkCount(RISK, {{8, 2}, {6, 3}}, {{HIT_INDEX, 1}}, 0, "risk: two or three together are safe");
	checkCount(RISK, {{20, 1}, {13, 4}, {8, 1}, {6, 4}, {5, 4}, {3, 1}}, {{18, 1}, {4, 4}, {3, 4}, {2, 3}, {1, 3}}, 44, "risk: single checkers add up, 5 + 17 + 22");
	checkCount(RISK, {{24, 2}, {13, 4}, {8, 4}, {6, 4}, {5, 1}}, START, 20, "risk: one single checker near the end");
	checkCount(RISK, {{24, 1}, {23, 1}, {13, 4}, {8, 4}, {6, 5}}, START, 3, "risk: two single checkers far back are cheaper");

	checkCount(RISK, {{HIT_INDEX, 1}, {8, 2}}, {{6, 2}}, 0, "risk: a checker that is already hit loses nothing more");
	checkCount(RISK, {{HIT_INDEX, 1}, {8, 1}}, {{6, 2}}, 17, "risk: but the single one on 8 does");
	checkCount(RISK, {{13, 2}, {3, 1}}, {{18, 1}}, 22, "risk: the checker on 3 is passed, but they can still come back");

	checkCount(RISK, {{13, 1}}, {{13, 1}}, 12, "risk: the last checkers can still meet");
	checkCount(RISK, {{12, 1}}, {{12, 1}}, 0, "risk: the last checkers have just passed each other");
	checkCount(RISK, {{10, 1}}, {{10, 1}}, 0, "risk: race with checkers outside home");
	checkCount(RISK, {{2, 1}, {1, 1}}, {{3, 2}}, 0, "risk: race at home");
	checkCount(RISK, {{3, 1}}, {{HIT_INDEX, 1}}, 22, "risk: their hit checker ends the race");
	checkCount(RISK, {{HIT_INDEX, 1}, {4, 1}}, {{2, 2}}, 21, "risk: my hit checker ends the race too");
	checkCount(RISK, {{5, 1}}, {}, 0, "risk: nobody is left to hit");
	checkCount(RISK, {{1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1}, {7, 1}, {8, 1}, {9, 1}, {10, 1}, {11, 1}, {12, 1}, {13, 1}, {14, 1}, {15, 1}},
		{{HIT_INDEX, 1}}, 255, "risk: the biggest possible");
}

void testClosedPointsOutsideHome() {
	checkCount(OUTSIDE_HOME, START, START, 3, "closed outside: start, 24, 13 and 8");
	checkCount(OUTSIDE_HOME, {{13, 2}, {10, 1}}, {{24, 1}}, 1, "closed outside: a single checker closes nothing");
	checkCount(OUTSIDE_HOME, {{13, 5}, {8, 2}}, {{24, 1}}, 2, "closed outside: five checkers are still one point");
	checkCount(OUTSIDE_HOME, {{7, 2}, {6, 2}}, {{HIT_INDEX, 1}}, 1, "closed outside: 7 is outside home, 6 is not");
	checkCount(OUTSIDE_HOME, {{24, 2}, {20, 2}}, {{6, 2}}, 2, "closed outside: points in their home count");

	checkCount(OUTSIDE_HOME, {{13, 2}, {8, 2}}, {{15, 1}}, 1, "closed outside: they are on my 10, so 8 is passed");
	checkCount(OUTSIDE_HOME, {{13, 2}, {11, 2}}, {{13, 1}}, 1, "closed outside: they are on my 12, right between 13 and 11");
	checkCount(OUTSIDE_HOME, {{10, 2}, {8, 2}}, {{24, 1}, {2, 5}}, 2, "closed outside: one checker far back is enough");
	checkCount(OUTSIDE_HOME, {{10, 2}, {8, 2}}, {{2, 5}}, 0, "closed outside: without it everything is passed");
	checkCount(OUTSIDE_HOME, {{13, 2}, {8, 2}}, {{HIT_INDEX, 1}, {2, 5}}, 2, "closed outside: a hit checker has to pass everything");
	checkCount(OUTSIDE_HOME, {{HIT_INDEX, 2}, {8, 2}}, {{24, 1}}, 1, "closed outside: two hit checkers are not a point");
	checkCount(OUTSIDE_HOME, {{10, 2}, {8, 2}}, {{5, 2}}, 0, "closed outside: race");
}

void testClosedPointsInHome() {
	checkCount(IN_HOME, START, START, 1, "closed home: start, only 6");
	checkCount(IN_HOME, {{6, 2}, {5, 1}}, {{HIT_INDEX, 1}}, 1, "closed home: a single checker closes nothing");
	checkCount(IN_HOME, {{6, 2}, {5, 2}, {4, 2}, {3, 2}, {2, 2}, {1, 2}}, {{HIT_INDEX, 1}}, 6, "closed home: all six points");
	checkCount(IN_HOME, {{8, 2}, {7, 2}}, {{HIT_INDEX, 1}}, 0, "closed home: 7 and 8 are outside");

	checkCount(IN_HOME, {{6, 4}, {5, 4}}, {{18, 1}}, 0, "closed home: they are on my 7, home is passed");
	checkCount(IN_HOME, {{6, 4}, {5, 4}}, {{HIT_INDEX, 1}}, 2, "closed home: the same points after a hit");
	checkCount(IN_HOME, {{6, 2}, {5, 2}, {3, 2}, {2, 2}}, {{21, 1}}, 2, "closed home: they are on my 4, only 6 and 5 are ahead");
	checkCount(IN_HOME, {{2, 2}}, {{HIT_INDEX, 1}}, 1, "closed home: 13 finished checkers are not a point");
	checkCount(IN_HOME, {{6, 2}, {5, 2}}, {{6, 2}}, 0, "closed home: race");
}

void testLongestWall() {
	checkCount(WALL, {{8, 1}, {6, 1}}, {{24, 1}}, 0, "wall: no closed points");
	checkCount(WALL, START, START, 1, "wall: separate points at the start");
	checkCount(WALL, {{7, 2}, {6, 2}}, {{24, 1}}, 2, "wall: continues from 7 to 6");
	checkCount(WALL, {{8, 2}, {7, 2}, {5, 2}, {4, 2}, {3, 2}}, {{24, 1}}, 3, "wall: an empty point breaks it");
	checkCount(WALL, {{8, 3}, {7, 2}, {6, 3}, {5, 1}, {4, 3}, {3, 3}}, START, 3, "wall: a single checker breaks it");

	checkCount(WALL, {{13, 2}, {12, 2}, {11, 2}, {8, 2}, {7, 2}}, {{24, 1}}, 3, "wall: the longest is the far one");
	checkCount(WALL, {{13, 2}, {12, 2}, {6, 2}, {5, 2}, {4, 2}}, {{24, 1}}, 3, "wall: the longest is the near one");
	checkCount(WALL, {{16, 2}, {15, 2}, {10, 2}, {9, 2}, {8, 2}, {3, 2}, {2, 2}}, {{HIT_INDEX, 1}}, 3, "wall: the longest is in the middle");
	checkCount(WALL, {{HIT_INDEX, 2}, {24, 2}, {23, 2}}, {{4, 2}}, 2, "wall: hit checkers do not continue it from 24");
	checkCount(WALL, {{2, 2}, {1, 2}}, {{HIT_INDEX, 1}}, 2, "wall: finished checkers do not continue it from 1");

	checkCount(WALL, {{13, 2}, {12, 2}, {6, 2}, {5, 2}, {4, 2}}, {{16, 1}}, 2, "wall: the longer one is passed, the other one still counts");
	checkCount(WALL, {{8, 2}, {7, 2}, {6, 3}, {5, 3}, {4, 3}, {3, 2}}, {{23, 2}, {13, 5}, {8, 3}, {6, 5}}, 6, "wall: six points, nobody can jump over");
	checkCount(WALL, {{9, 2}, {8, 2}, {7, 2}, {6, 2}, {5, 2}, {4, 2}, {3, 2}}, {{24, 1}}, 7, "wall: seven points");
	checkCount(WALL, {{6, 2}, {5, 2}, {4, 2}}, {{6, 2}}, 0, "wall: race");
}

void testHitCheckers() {
	checkCount(HIT, {{24, 1}}, {{6, 2}}, 0, "hit: none");
	checkCount(HIT, {{HIT_INDEX, 1}}, {{6, 2}}, 1, "hit: one");
	checkCount(HIT, {{HIT_INDEX, 3}, {6, 2}}, {{6, 2}}, 3, "hit: three");
	checkCount(HIT, {{6, 2}}, {{HIT_INDEX, 2}}, 0, "hit: theirs do not count as mine");
}

void testFinishedCheckers() {
	checkCount(FINISHED, START, START, 0, "finished: none at the start");
	checkCount(FINISHED, {{2, 1}, {1, 1}}, {{3, 2}}, 13, "finished: all but two");
	checkCount(FINISHED, START, {{3, 2}}, 0, "finished: theirs do not count as mine");
	checkCount(FINISHED, {}, {{3, 2}}, 15, "finished: the game is won");
}

void testWastedSixths() {
	checkCount(WASTED, START, START, 0, "wasted: nothing on 6 and farther");
	checkCount(WASTED, {{5, 1}}, {{3, 2}}, 1, "wasted: on 5 only a 6 loses a step");
	checkCount(WASTED, {{4, 1}}, {{3, 2}}, 3, "wasted: on 4, 1 + 2");
	checkCount(WASTED, {{3, 1}}, {{3, 2}}, 6, "wasted: on 3, 1 + 2 + 3");
	checkCount(WASTED, {{2, 1}}, {{3, 2}}, 10, "wasted: on 2, 1 + 2 + 3 + 4");
	checkCount(WASTED, {{1, 1}}, {{3, 2}}, 15, "wasted: on 1, 1 + 2 + 3 + 4 + 5");
	checkCount(WASTED, {{3, 4}, {2, 9}}, {{3, 2}}, 114, "wasted: every checker counts, 24 + 90");
	checkCount(WASTED, {{HIT_INDEX, 1}, {13, 2}, {2, 2}}, {{6, 2}}, 20, "wasted: counts also before the race");
	checkCount(WASTED, {}, {{3, 2}}, 0, "wasted: everything is finished");
	checkCount(WASTED, {{1, 15}}, {{HIT_INDEX, 1}}, 225, "wasted: the biggest possible");
}

void testCheckersOutsideHome() {
	checkCount(NOT_HOME, START, START, 0, "not home: not counted before the race");
	checkCount(NOT_HOME, {{13, 1}}, {{13, 1}}, 0, "not home: the last checkers can still meet");
	checkCount(NOT_HOME, {{12, 1}}, {{12, 1}}, 1, "not home: the last checkers have just passed each other");
	checkCount(NOT_HOME, {{10, 2}, {7, 1}, {6, 4}, {3, 3}}, {{5, 2}}, 3, "not home: 7 is outside, 6 is home");
	checkCount(NOT_HOME, {{10, 2}, {7, 1}}, {{HIT_INDEX, 1}}, 0, "not home: their hit checker ends the race");
	checkCount(NOT_HOME, {{24, 1}}, {}, 1, "not home: the farthest point counts too");
	checkCount(NOT_HOME, {{6, 3}, {1, 2}}, {{5, 2}}, 0, "not home: everybody is home");
}

void testOccupiedHomePoints() {
	checkCount(OCCUPIED, START, START, 0, "occupied: not counted before the race");
	checkCount(OCCUPIED, {{6, 3}, {4, 1}, {1, 2}}, {{3, 2}}, 3, "occupied: one checker is enough");
	checkCount(OCCUPIED, {{10, 2}, {7, 1}, {3, 3}}, {{5, 2}}, 1, "occupied: points outside home do not count");
	checkCount(OCCUPIED, {{6, 1}, {5, 1}, {4, 1}, {3, 1}, {2, 1}, {1, 1}}, {{6, 2}}, 6, "occupied: all six points");
	checkCount(OCCUPIED, {{6, 3}, {4, 1}}, {{HIT_INDEX, 1}}, 0, "occupied: their hit checker ends the race");
	checkCount(OCCUPIED, {}, {{3, 2}}, 0, "occupied: everything is finished");
}

vector<int> getDifferences(const Position& position, uint8_t player) {
	int result[7];
	PositionFeatures(position).differences(player, result);
	return vector<int>(result, result + 7);
}

// Checks x1 to x7 from my side. From the other side they must be the same with the opposite sign.
void checkDifferences(const vector<Stack>& mine, const vector<Stack>& theirs, const vector<int>& expected, const string& name) {
	Position position = board(mine, theirs);
	vector<int> fromTheirSide = getDifferences(position, 1);
	bool allGood = isPossible(position) && getDifferences(position, 0) == expected;
	for (size_t i = 0; i < expected.size(); i++) {
		if (fromTheirSide[i] != -expected[i])
			allGood = false;
	}
	check(allGood, "differences: " + name);
}

// The expected numbers were counted by hand.
void testDifferences() {
	checkDifferences(START, START, {0, 0, 0, 0, 0, 0, 0}, "start, everything is equal");

	checkDifferences({{20, 1}, {13, 4}, {8, 1}, {6, 4}, {5, 4}, {3, 1}}, {{18, 1}, {4, 4}, {3, 4}, {2, 3}, {1, 3}},
		{72, 37, 1, 0, 1, 0, 0}, "before a hit");
	checkDifferences({{20, 1}, {13, 4}, {7, 1}, {6, 4}, {5, 4}, {3, 1}}, {{HIT_INDEX, 1}, {4, 4}, {3, 4}, {2, 3}, {1, 3}},
		{64, 45, 1, 2, 2, -1, 0}, "after the hit my home blocks them");

	checkDifferences({{24, 2}, {13, 4}, {8, 4}, {6, 4}, {5, 1}}, START, {-6, 20, 0, 0, 0, 0, 0}, "first turn 5-1 with one expensive single checker");
	checkDifferences({{24, 1}, {23, 1}, {13, 4}, {8, 4}, {6, 5}}, START, {-6, 3, -1, 0, 0, 0, 0}, "first turn 5-1 with two cheap single checkers");

	const vector<Stack> theirsBehind = {{23, 2}, {13, 5}, {8, 3}, {6, 5}};
	checkDifferences({{8, 2}, {7, 2}, {6, 3}, {5, 3}, {4, 3}, {3, 2}}, theirsBehind, {-84, 0, 1, 4, 5, 0, 0}, "wall of six");
	checkDifferences({{13, 2}, {10, 2}, {6, 3}, {5, 3}, {4, 3}, {3, 2}}, theirsBehind, {-68, 0, 0, 4, 3, 0, 0}, "as many points, but with gaps");
	checkDifferences({{8, 3}, {7, 2}, {6, 3}, {5, 1}, {4, 3}, {3, 3}}, START, {-85, 20, 1, 3, 2, 0, 0}, "a single checker inside the wall");

	const vector<Stack> theirWall = {{13, 3}, {8, 2}, {7, 2}, {6, 3}, {5, 3}, {4, 2}};
	checkDifferences({{22, 1}, {13, 3}, {8, 3}, {6, 5}, {5, 3}}, theirWall, {20, 3, -2, -3, -4, 0, 0}, "my last checker is behind their wall");
	checkDifferences({{15, 1}, {13, 4}, {8, 3}, {6, 4}, {5, 3}}, theirWall, {20, 10, 0, 0, 0, 0, 0}, "it has passed their wall");

	const vector<Stack> theirClosedHome = {{13, 5}, {8, 3}, {6, 3}, {5, 2}, {4, 2}};
	checkDifferences({{HIT_INDEX, 1}, {13, 4}, {8, 3}, {6, 4}, {5, 3}}, theirClosedHome, {15, 0, -1, -3, -2, 1, 0}, "a hit checker");
	checkDifferences({{24, 1}, {13, 4}, {8, 3}, {6, 5}, {5, 2}}, theirClosedHome, {15, 1, -1, -3, -2, 0, 0}, "the same distance without a hit checker");

	checkDifferences({{2, 1}, {1, 1}}, {{3, 2}}, {-3, 0, 0, 0, 0, 0, 0}, "race, both finished 13");
	checkDifferences({{1, 3}}, {{3, 2}}, {-3, 0, 0, 0, 0, 0, -1}, "race, same distance with one checker more");
	checkDifferences({{2, 2}, {1, 2}}, {{3, 2}}, {0, 0, 0, 0, 0, 0, -2}, "race, closed points do not matter");
}

void testKeepsItsOwnCopy() {
	Position position = board({{8, 1}, {6, 2}}, {{18, 1}});
	PositionFeatures before(position);
	position.move(0, 8, 1); // hits their checker on my 7
	PositionFeatures after(position);
	check(before.hitCheckers(1) == 0 && before.stepsAtRisk(0) == 17 && before.closedPointsInHome(0) == 0, "copy: a later move does not change the counts");
	check(after.hitCheckers(1) == 1 && after.stepsAtRisk(0) == 18 && after.closedPointsInHome(0) == 1, "copy: the new board has new counts");
}

int main() {
	testDistanceToFinish();
	testStepsAtRisk();
	testClosedPointsOutsideHome();
	testClosedPointsInHome();
	testLongestWall();
	testHitCheckers();
	testFinishedCheckers();
	testWastedSixths();
	testCheckersOutsideHome();
	testOccupiedHomePoints();
	testDifferences();
	testKeepsItsOwnCopy();
	return printResult();
}
