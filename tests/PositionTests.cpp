#include "../core/Position.h"
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

int failures = 0;

void check(bool condition, const string& name) {
	cout << (condition ? "ok    " : "FAIL  ") << name << "\n";
	if (!condition)
		failures++;
}

// Some checkers on one point: {10, 2} means 2 checkers on point 10. Used only to describe boards in the tests.
struct Stack {
	int point;
	int count;
};

// Builds a position. Player 0 is "me". Each side uses its own numbering, the missing checkers are finished.
Position board(const vector<Stack>& mine, const vector<Stack>& theirs) {
	Position position;
	const vector<Stack> sides[2] = { mine, theirs };
	for (int player = 0; player < 2; player++) {
		position.checkers[player][FINISHED_INDEX] = CHECKERS_PER_PLAYER;
		for (const Stack& stack : sides[player]) {
			position.checkers[player][stack.point] += stack.count;
			position.checkers[player][FINISHED_INDEX] -= stack.count;
		}
	}
	return position;
}

bool isOnlyTurn(const vector<Turn>& turns, const Position& expected) {
	return turns.size() == 1 && turns[0].position == expected;
}

// ---------- One checker ----------

void testStartingPosition() {
	Position position = Position::startingPosition();
	check(position.distanceToFinish(0) == 167 && position.distanceToFinish(1) == 167, "start: both need 167 steps");
	check(position.farthestPoint(0) == 24, "start: farthest checker is on 24");
	check(!position.hasWon(0) && !position.hasWon(1), "start: nobody has won");

	bool nobodyIsOut = true;
	for (int player = 0; player < 2; player++) {
		if (position.checkers[player][HIT_INDEX] > 0 || position.checkers[player][FINISHED_INDEX] > 0)
			nobodyIsOut = false;
	}
	check(nobodyIsOut, "start: no hit and no finished checkers");

	// Each player counts from their own side, so a mirrored board means two equal arrays.
	check(equal(position.checkers[0], position.checkers[0] + 26, position.checkers[1]), "start: the board is symmetric");
}

void checkDistances(const Position& position, int mine, int theirs, const string& name) {
	check(position.distanceToFinish(0) == mine && position.distanceToFinish(1) == theirs, "distance: " + name);
}

void testDistance() {
	// one kind of checkers
	checkDistances(board({{FINISHED_INDEX, 15}}, {{HIT_INDEX, 15}}), 0, 375, "all finished against all hit");
	checkDistances(board({{22, 15}}, {{6, 15}}), 330, 90, "all in play on one point");

	// two kinds
	checkDistances(board({{22, 3}, {FINISHED_INDEX, 12}}, {{HIT_INDEX, 3}, {FINISHED_INDEX, 12}}), 66, 75, "in play or hit, the rest finished");
	checkDistances(board({{HIT_INDEX, 2}, {10, 13}}, {{HIT_INDEX, 1}, {1, 14}}), 180, 39, "hit and in play, nobody finished");

	// all three kinds
	Position mixed = board({{HIT_INDEX, 2}, {13, 3}, {6, 4}, {1, 1}, {FINISHED_INDEX, 5}},
	                       {{HIT_INDEX, 1}, {20, 2}, {7, 3}, {2, 4}, {FINISHED_INDEX, 5}});
	checkDistances(mixed, 50 + 39 + 24 + 1, 25 + 40 + 21 + 8, "hit, in play and finished together");

	// how moves change it
	Position position = board({{10, 1}, {2, 1}}, {{18, 1}, {3, 1}}); // their 18 is my 7
	checkDistances(position, 12, 21, "before the hit");
	position.move(0, 10, 3);
	checkDistances(position, 9, 28, "after the hit: mine drops by 3, theirs grows from 18 to 25");

	position = board({{2, 1}}, {{5, 1}});
	position.move(0, 2, 6);
	checkDistances(position, 0, 5, "finishing from 2 with a 6 drops it by 2, not by 6");
}

void testSimpleMove() {
	Position position = board({{10, 2}}, {{1, 1}});
	check(position.move(0, 10, 3) && position == board({{10, 1}, {7, 1}}, {{1, 1}}), "move: one checker goes from 10 to 7");
	check(!position.canMove(0, 9, 3), "move: no checker on the point");
	check(!position.canMove(0, FINISHED_INDEX, 3) && !position.canMove(0, 200, 3), "move: point outside the board");
}

void testBlockedPoint() {
	Position position = board({{10, 1}}, {{18, 2}}); // their 18 is my 7
	Position before = position;
	check(!position.move(0, 10, 3), "blocked: two opponent checkers stop the move");
	check(position == before, "blocked: a refused move changes nothing");
}

void testHit() {
	Position position = board({{10, 1}}, {{18, 1}});
	check(position.move(0, 10, 3) && position == board({{7, 1}}, {{HIT_INDEX, 1}}), "hit: a single checker is sent out");

	position = board({{18, 1}}, {{10, 1}});
	check(position.move(1, 10, 3) && position == board({{HIT_INDEX, 1}}, {{7, 1}}), "hit: works the same for player 1");
}

void testEntering() {
	Position position = board({{HIT_INDEX, 1}, {10, 1}}, {{4, 2}}); // their 4 is my 21
	check(!position.canMove(0, 10, 3), "entering: other checkers must wait");
	check(!position.canMove(0, HIT_INDEX, 4), "entering: blocked point");
	check(position.move(0, HIT_INDEX, 3) && position.checkers[0][22] == 1, "entering: die 3 leads to point 22");

	position = board({{HIT_INDEX, 1}}, {{3, 1}}); // their 3 is my 22
	check(position.move(0, HIT_INDEX, 3) && position == board({{22, 1}}, {{HIT_INDEX, 1}}), "entering: can hit on the way in");
}

void testFinishing() {
	Position position = board({{6, 1}, {4, 1}}, {});
	check(position.canMove(0, 4, 4), "finishing: exact die");
	check(position.canMove(0, 6, 2), "finishing: moving inside home is allowed too");
	check(!position.canMove(0, 4, 5), "finishing: bigger die is refused while a checker is behind");
	check(board({{4, 1}, {2, 1}}, {}).canMove(0, 4, 6), "finishing: bigger die works for the farthest checker");
	check(!board({{7, 1}, {2, 1}}, {}).canMove(0, 2, 2), "finishing: refused with a checker outside home");
	check(!board({{HIT_INDEX, 1}, {2, 1}}, {}).canMove(0, 2, 2), "finishing: refused with a hit checker");

	// Point 0 mirrors to the opponent's 25, so their hit checkers must stay as they are.
	position = board({{1, 1}}, {{HIT_INDEX, 1}});
	check(position.move(0, 1, 1) && position == board({}, {{HIT_INDEX, 1}}), "finishing: does not touch the opponent");
	check(position.hasWon(0) && !position.hasWon(1), "finishing: the last checker wins");
}

// ---------- Whole turns ----------

// The turns must lead to exactly these positions, in any order.
bool areExactly(const vector<Turn>& turns, const vector<Position>& expected) {
	for (const Position& position : expected) {
		bool found = false;
		for (const Turn& turn : turns) {
			if (turn.position == position)
				found = true;
		}
		if (!found)
			return false;
	}
	return turns.size() == expected.size();
}

// One checker goes from 10 to 3 with dice 2 and 5, through 8 or through 5. Their 17 and 20 are my 8 and 5.
void testTwoPaths() {
	vector<Turn> turns = board({{10, 1}}, {}).legalTurns(0, 2, 5);
	check(isOnlyTurn(turns, board({{3, 1}}, {})), "paths: both free, one position");

	turns = board({{10, 1}}, {{17, 1}}).legalTurns(0, 2, 5);
	check(areExactly(turns, { board({{3, 1}}, {{HIT_INDEX, 1}}), board({{3, 1}}, {{17, 1}}) }), "paths: one hits on the way, the other does not");

	turns = board({{10, 1}}, {{17, 1}, {20, 1}}).legalTurns(0, 2, 5);
	check(areExactly(turns, { board({{3, 1}}, {{HIT_INDEX, 1}, {20, 1}}), board({{3, 1}}, {{17, 1}, {HIT_INDEX, 1}}) }), "paths: each one hits a different checker");

	turns = board({{10, 1}}, {{17, 2}}).legalTurns(0, 2, 5);
	check(isOnlyTurn(turns, board({{3, 1}}, {{17, 2}})), "paths: one is blocked, the other is free");

	turns = board({{10, 1}}, {{17, 2}, {20, 1}}).legalTurns(0, 2, 5);
	check(isOnlyTurn(turns, board({{3, 1}}, {{17, 2}, {HIT_INDEX, 1}})), "paths: one is blocked, the other must hit");
}

void testMostDiceMustBePlayed() {
	// From 10 with dice 2 and 3. Their 17, 18 and 20 are my 8, 7 and 5.
	check(isOnlyTurn(board({{10, 1}}, {}).legalTurns(0, 2, 3), board({{5, 1}}, {})), "turn: both orders give one position");
	check(isOnlyTurn(board({{10, 1}}, {{18, 2}}).legalTurns(0, 2, 3), board({{5, 1}}, {{18, 2}})), "turn: only one order plays both dice");
	check(isOnlyTurn(board({{10, 1}}, {{20, 2}}).legalTurns(0, 2, 3), board({{7, 1}}, {{20, 2}})), "turn: only one die fits, so the larger one");
	check(isOnlyTurn(board({{10, 1}}, {{18, 2}, {20, 2}}).legalTurns(0, 2, 3), board({{8, 1}}, {{18, 2}, {20, 2}})), "turn: only the smaller die is possible");

	// Playing 5 from 20 leaves no 2 for anyone, so the 5 must be played from 9, which leaves 4 to 2.
	vector<Stack> wall = {{7, 2}, {12, 2}, {18, 2}}; // my 18, 13 and 7
	check(isOnlyTurn(board({{20, 1}, {9, 1}}, wall).legalTurns(0, 5, 2), board({{20, 1}, {2, 1}}, wall)), "turn: a choice that wastes a die is not allowed");
}

bool isMove(const Move& move, int from, int die) {
	return move.from == from && move.die == die;
}

void testMovesOfTurn() {
	// Their 17 is my 8, so the only way from 10 is through 5.
	Turn turn = board({{10, 1}}, {{17, 2}}).legalTurns(0, 2, 5)[0];
	check(turn.moveCount == 2 && isMove(turn.moves[0], 10, 5) && isMove(turn.moves[1], 5, 2), "moves: 10 to 5, then 5 to 3");

	turn = board({{HIT_INDEX, 1}, {3, 1}}, {}).legalTurns(0, 6, 6)[0];
	check(turn.moveCount == 4 && isMove(turn.moves[0], HIT_INDEX, 6) && isMove(turn.moves[3], 7, 6), "moves: a double has four, the hit checker is first");

	turn = board({{10, 1}}, {{17, 2}, {20, 2}}).legalTurns(0, 2, 5)[0];
	check(turn.moveCount == 0, "moves: a skipped turn has none");
}

void testDoubles() {
	// One checker goes 20, 17, 14, 11, 8 with double 3. The opponent blocks the point after "moves" steps.
	for (int moves = 0; moves <= 4; moves++) {
		int end = 20 - 3 * moves;
		vector<Stack> wall;
		if (moves < 4)
			wall = {{25 - (end - 3), 2}};
		check(isOnlyTurn(board({{20, 1}}, wall).legalTurns(0, 3, 3), board({{end, 1}}, wall)), "double: " + to_string(moves) + " moves possible");
	}
	check(isOnlyTurn(board({{1, 1}}, {}).legalTurns(0, 6, 6), board({}, {})), "double: the game ends before all dice are played");
	check(isOnlyTurn(board({{8, 2}}, {}).legalTurns(0, 3, 3), board({{2, 2}}, {})), "double: two checkers from the same point share the four moves");

	// The checker on 20 can move once, because 14 is blocked. The other one moves until it cannot finish.
	vector<Stack> wall = {{11, 2}};
	check(isOnlyTurn(board({{20, 1}, {9, 1}}, wall).legalTurns(0, 3, 3), board({{17, 1}, {3, 1}}, wall)), "double: only 3 of the 4 dice can be played (1 + 2)");
	// Moving only the front checker gives 3 moves. That turn must be dropped, because 1 + 3 plays all four.
	check(isOnlyTurn(board({{20, 1}, {12, 1}}, wall).legalTurns(0, 3, 3), board({{17, 1}, {3, 1}}, wall)), "double: a turn with 3 moves is dropped when 4 are possible");
}

void testForcedEntering() {
	vector<Stack> wall = {{7, 2}}; // my 18, where 25 ends with dice 2 and 5
	check(isOnlyTurn(board({{HIT_INDEX, 1}}, wall).legalTurns(0, 2, 5), board({{20, 1}}, wall)), "forced: enters with either die but not both, so with the larger");

	wall = {{5, 2}, {7, 2}}; // my 20 and 18
	check(isOnlyTurn(board({{HIT_INDEX, 1}, {10, 1}}, wall).legalTurns(0, 2, 5), board({{23, 1}, {5, 1}}, wall)), "forced: enters only with the 2, then only 10 can play the 5");

	check(isOnlyTurn(board({{HIT_INDEX, 5}, {10, 1}}, {}).legalTurns(0, 3, 3), board({{HIT_INDEX, 1}, {22, 4}, {10, 1}}, {})), "forced: a double brings in four of five hit checkers");
}

void testForcedFinishing() {
	// My 1 is blocked. Only 7 to 6 brings everybody home, and then the 6 can be played.
	vector<Stack> wall = {{24, 2}};
	check(isOnlyTurn(board({{7, 1}, {5, 1}}, wall).legalTurns(0, 1, 6), board({{5, 1}}, wall)), "forced: the 1 must bring the last checker home for the 6");

	// After 8 to 6 there are three more moves for the checker on 6 and the three on 2.
	check(areExactly(board({{8, 1}, {2, 3}}, {}).legalTurns(0, 2, 2), { board({{6, 1}}, {}), board({{4, 1}, {2, 1}}, {}), board({{2, 3}}, {}) }), "forced: a double comes home and finishes in one turn");

	// 6 to 4 makes 4 the farthest point, so the 5 can finish from it.
	check(areExactly(board({{6, 1}, {4, 1}}, {}).legalTurns(0, 2, 5), { board({{4, 1}}, {}), board({{2, 1}, {1, 1}}, {}) }), "forced: the first die allows a bigger die to finish");

	check(isOnlyTurn(board({{5, 1}}, {}).legalTurns(0, 6, 1), board({}, {})), "forced: one die or two, the last checker still wins once");
}

void testTwoHitsInOneTurn() {
	// From 10 through 8 (their 17) or 5 to 3 (their 22).
	vector<Turn> turns = board({{10, 1}}, {{17, 1}, {22, 1}}).legalTurns(0, 2, 5);
	check(areExactly(turns, { board({{3, 1}}, {{HIT_INDEX, 2}}), board({{3, 1}}, {{17, 1}, {HIT_INDEX, 1}}) }), "hit: one checker can hit two in a turn");
}

// No roll lets the player move.
bool isStuck(const Position& position, int player) {
	for (int die1 = 1; die1 <= 6; die1++) {
		for (int die2 = die1; die2 <= 6; die2++) {
			vector<Turn> turns = position.legalTurns(player, die1, die2);
			if (!isOnlyTurn(turns, position) || turns[0].moveCount != 0)
				return false;
		}
	}
	return true;
}

void testDeadlock() {
	const vector<Stack> closedHome = {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}};
	vector<Stack> closedHomeAndHit = closedHome;
	closedHomeAndHit.push_back({HIT_INDEX, 1});

	Position oneSide = board({{HIT_INDEX, 1}, {10, 1}}, closedHome);
	check(isStuck(oneSide, 0) && !isStuck(oneSide, 1), "deadlock: one side waits, the other can always move");

	// Cannot happen in a real game: the last checker to enter would stand in the "closed" home.
	Position bothSides = board(closedHomeAndHit, closedHomeAndHit);
	check(isStuck(bothSides, 0) && isStuck(bothSides, 1), "deadlock: both hit against closed homes, nobody can ever move");
}

void testTurnsFromStart() {
	for (int player = 0; player < 2; player++) {
		string name = "start, player " + to_string(player) + ": ";
		// 24-18, 13-7 and 8-2 are free, every second step is blocked: four moves from 2, 5 and 3 checkers.
		check(Position::startingPosition().legalTurns(player, 6, 6).size() == 11, name + "11 turns with double 6");
		// The 5 is 13-8 or 8-3, the 6 is 24-18, 13-7 or 8-2, or one checker plays both from 24 to 13.
		check(Position::startingPosition().legalTurns(player, 6, 5).size() == 7, name + "7 turns with 6 and 5");
	}
}

void testTurnsWithHitCheckers() {
	Position position = board({{HIT_INDEX, 2}, {10, 1}}, {{4, 2}});
	check(isOnlyTurn(position.legalTurns(0, 3, 4), board({{HIT_INDEX, 1}, {22, 1}, {10, 1}}, {{4, 2}})), "hit checkers: one of two enters, nothing else moves");

	position = board({{HIT_INDEX, 1}, {10, 1}}, {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}});
	check(isOnlyTurn(position.legalTurns(0, 3, 4), position), "hit checkers: closed home, the turn is skipped");
}

int main() {
	testStartingPosition();
	testDistance();
	testSimpleMove();
	testBlockedPoint();
	testHit();
	testEntering();
	testFinishing();
	testTwoPaths();
	testMostDiceMustBePlayed();
	testMovesOfTurn();
	testDoubles();
	testTurnsWithHitCheckers();
	testForcedEntering();
	testForcedFinishing();
	testTwoHitsInOneTurn();
	testDeadlock();
	testTurnsFromStart();

	cout << "\nfailed: " << failures << "\n";
	return failures > 0; // a non-zero exit code tells ctest that the tests failed
}
