#pragma once
#include "Player.h"
#include <random>

// Chooses any legal turn with the same chance. The weakest opponent, used for comparison.
class RandomPlayer : public Player {
	std::mt19937& rng; // from outside, so that the same seed repeats the whole game

public:
	explicit RandomPlayer(std::mt19937& rng);
	Turn chooseTurn(const Game& game) override;
};
