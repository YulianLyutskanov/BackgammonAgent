#pragma once
#include <cstdint>
#include <ostream>
#include <vector>

// Searches for the weights of x2 to x9 of Beta Yuli that win the most games. The weight of x1 stays -1 (see geneticAlgorithm.h).
//
//     start      random individuals
//     evaluate   everyone plays gamesPerIndividual games against Beta Yuli with the weights chosen by hand
//     next       the 10 best survive, the rest are children: tournament, crossover, mutation, repair
//     end        the 3 best play 20000 new games each and the winner is returned
//
// What is different from the first algorithm, after what we learned from it:
//     - The opponent is always the same, so the games of the survivors add up from generation to generation.
//       The longer somebody stays at the top, the less it can be luck. There is no separate champion for the same reason.
//     - The weight of x3 may become negative, because the first training pushed it down to its limit 0.
//     - Fewer generations of more individuals, and five times more games for the final choice.
//
// Writes every individual of every generation to log. The same seed always gives the same result.
// Uses the dice from seed * 1000000 on, so other experiments must stay away from them. With a big seed this number does
// not fit in 32 bits and only its last 32 bits are used.
std::vector<double> betaGeneticAlgorithm(uint8_t depth, int gamesPerIndividual, unsigned seed, std::ostream& log);
