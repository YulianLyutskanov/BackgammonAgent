#pragma once
#include <vector>

// The weights of the nine features of Beta Yuli (see BetaEvaluator), also chosen by reasoning.
// The unit is one step, as in MANUAL_WEIGHTS, and x1 to x6 have the same weights as there.
const std::vector<double> BETA_WEIGHTS = {
	-1,       // x1 distance to finish
	-0.25,    // x2 steps at risk
	2,        // x3 closed points outside home
	6,        // x4 closed points in home
	5,        // x5 longest wall
	-3,       // x6 hit checkers
	-1.0 / 6, // x7 wasted steps: a lost step costs as much as any other step, and they are counted in sixths.
	          //    A checker on 1 costs 1 + 2.5 = 3.5 steps, exactly what Alpha Yuli gives for finishing it.
	-1,       // x8 checkers outside home: each one still needs a part of a die to come in
	1,        // x9 occupied points in home: each one saves about a step when its die is rolled
};
