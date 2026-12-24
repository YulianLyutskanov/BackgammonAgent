#pragma once
#include "Evaluator.h"
#include "Player.h"

// Looks some turns ahead and chooses the turn with the best value (expectiminimax).
//     depth 1: only my turn, the evaluator judges every board that I can reach
//     depth 2: also the best answer of the opponent to each of the 21 rolls
//
// The tree has two kinds of steps, and three functions that call each other walk through it:
//     valueAfterTurn    a turn has just ended: judge the board, or go on with the other player
//     averageOverRolls  the dice: every roll counts as much as its chance (CHANCE)
//     bestTurnValue     the player takes the turn that is best for them (MAX)
// There is no separate MIN. What is good for one player is equally bad for the other, so the opponent
// also takes the best for themselves, and valueAfterTurn turns the sign around.
class ExpectiminimaxPlayer : public Player {
	const Evaluator& evaluator; // not a copy: it must live as long as the player
	uint8_t depth;

	double averageOverRolls(const Position& position, uint8_t player, uint8_t depth) const;
	double bestTurnValue(const Position& position, uint8_t player, uint8_t die1, uint8_t die2, uint8_t depth) const;

public:
	ExpectiminimaxPlayer(const Evaluator& evaluator, uint8_t depth);
	Turn chooseTurn(const Game& game) override;

	// What the board is worth for the player who has just finished a turn. This turn counts in the depth.
	double valueAfterTurn(const Position& position, uint8_t player, uint8_t depth) const;
};
