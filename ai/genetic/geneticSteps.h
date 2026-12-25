#pragma once
#include <random>
#include <vector>

// The steps that do not depend on which agent is trained. They work with the genes of an individual,
// and genes[i] says how many times a weight is bigger than the one chosen by hand.

double randomBetween(double low, double high, std::mt19937& rng);

// Crossover, first way: for every gene a coin decides which parent it comes from. This keeps the population diverse.
std::vector<double> mixGenes(const std::vector<double>& parent1, const std::vector<double>& parent2, std::mt19937& rng);

// Crossover, second way: the average of the parents. Good parents are often good only by luck, and each one is wrong
// in a different way, so the average is usually closer to the best weights than either of them.
std::vector<double> averageGenes(const std::vector<double>& parent1, const std::vector<double>& parent2);

// Every gene moves with this chance, up or down by at most step. This is where really new values come from:
// crossover never leaves the space between the parents. The gene may leave its limits, so repair the child after that.
void mutate(std::vector<double>& genes, double chance, double step, std::mt19937& rng);

// Goes evenly from first (in generation 1) to last (in the last generation).
double fade(double first, double last, int generation, int generationCount);
