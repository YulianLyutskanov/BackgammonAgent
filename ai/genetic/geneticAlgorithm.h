#pragma once
#include <cstdint>
#include <ostream>
#include <vector>

// Searches for the weights of x2 to x7 that win the most games. The weight of x1 stays -1: if all weights are
// multiplied by the same number, the agent plays in the same way, so only the ratios between them matter.
//
//     start      random individuals
//     evaluate   everyone plays gamesPerIndividual games: half against the manual weights, half against the champion
//     next       the 5 best survive, the rest are children: tournament, crossover, mutation, repair
//     champion   the best individual so far. It starts as the manual weights and is challenged every 10 generations
//     end        the best of the last generation and the champion play again with new dice, and one of them is returned
//
// Writes one line per generation to log. The same seed always gives the same result.
// Uses the dice from seed * 1000000 on, so other experiments must stay away from them.
std::vector<double> geneticAlgorithm(uint8_t depth, int gamesPerIndividual, unsigned seed, std::ostream& log);
