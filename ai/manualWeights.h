#pragma once
#include <vector>

// The weights of x1 to x7 (see PositionFeatures), chosen by reasoning before any game was played with them.
// They are never tuned afterwards, otherwise the comparison with the learned evaluations would not be fair.
// The unit is one step: every weight says how many steps one more of this feature is worth.
const std::vector<double> MANUAL_WEIGHTS = {
	-1,    // x1 distance to finish: the unit itself
	-0.25, // x2 steps at risk: a single checker is hit by about a quarter of the rolls
	2,     // x3 closed points outside home: they only stop checkers that want to pass
	6,     // x4 closed points in home: they also stop hit checkers from entering
	5,     // x5 longest wall: six in a row cannot be passed at all
	-3,    // x6 hit checkers: the lost steps are already in x1, this is the waiting to enter
	3.5,   // x7 finished checkers: each one saves at least one die, 3.5 steps on average
};
