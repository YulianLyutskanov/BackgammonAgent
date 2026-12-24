#pragma once
#include "../core/Position.h"
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// Shared by all test programs.

inline int failures = 0;

inline void check(bool condition, const string& name) {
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
inline Position board(const vector<Stack>& mine, const vector<Stack>& theirs) {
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

// A non-zero exit code tells ctest that the tests failed.
inline int printResult() {
	cout << "\nfailed: " << failures << "\n";
	return failures > 0;
}
