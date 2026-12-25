#pragma once
#include "../players/Player.h"
#include <cstdint>
#include <random>

// Plays a whole game and returns the winner: 0 or 1. Throws logic_error if a player chooses a forbidden turn.
uint8_t playGame(Player& player0, Player& player1, uint8_t firstPlayer, std::mt19937& rng);
