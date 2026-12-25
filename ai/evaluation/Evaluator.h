#pragma once
#include "../../core/Position.h"
#include <cstdint>

// Judges a board with one number. The search is always the same, only the evaluator changes in the experiments.
class Evaluator {
public:
	virtual ~Evaluator() = default;

	// How good the board is for the player who HAS JUST FINISHED their turn. Bigger is better.
	// A won game must be worth more than any other board.
	virtual double evaluate(const Position& position, uint8_t player) const = 0;
};
