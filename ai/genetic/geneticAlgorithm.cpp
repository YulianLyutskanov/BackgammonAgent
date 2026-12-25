#include "geneticAlgorithm.h"
#include "../evaluation/WeightedEvaluator.h"
#include "../evaluation/manualWeights.h"
#include "../games/winRate.h"
#include "../players/ExpectiminimaxPlayer.h"
#include <algorithm>
#include <random>
using namespace std;

const int POPULATION_SIZE = 50;
const int GENERATIONS = 60;
const int TOURNAMENT_SIZE = 3; // bigger = stronger pressure towards the best individuals
const int ELITE_COUNT = 5;     // the best individuals that survive unchanged into the next generation

const int GENE_COUNT = 6;      // x2 to x7
const double MAX_GENE = 5;     // with it no unfinished board is worth more than 941, and a won game is worth 1000

// Mutation gets weaker from the first generation to the last: first search widely, then only polish.
const double FIRST_CHANCE = 1; // every gene of a child changes
const double LAST_CHANCE = 1.0 / GENE_COUNT; // on average one gene changes
const double FIRST_STEP = 1.5; // the biggest change of a gene
const double LAST_STEP = 0.15;

const uint16_t TRAINING_TURNS = 3;   // search only the 3 most promising turns, about 5 times faster
const int CHAMPION_PERIOD = 10;      // generations between two challenges for the title
const int FINALIST_COUNT = 5;
const int DECISIVE_GAME_COUNT = 4000; // for the champion and the final choice, where luck would cost the most

struct Individual {
	vector<double> genes; // genes[i] = how many times the manual weight, so all genes have the same scale
	double winRateAgainstManual;
	double winRateAgainstChampion;
	double fitness; // the average of the two
};

static mt19937 rng;       // only for the algorithm, the games have their own dice
static unsigned nextSeed; // the first dice that nobody has played with

// Returns the first of count new seeds. One per game is more than enough, because a pair of games shares one.
static unsigned takeSeeds(int count) {
	unsigned first = nextSeed;
	nextSeed += count;
	return first;
}

static double randomBetween(double low, double high) {
	return low + (high - low) * rng() / rng.max();
}

static vector<double> toWeights(const Individual& individual) {
	vector<double> weights = MANUAL_WEIGHTS;
	for (int i = 0; i < GENE_COUNT; i++) {
		weights[i + 1] *= individual.genes[i]; // weights[0] is for x1 and stays -1
	}
	return weights;
}

static bool hasHigherFitness(const Individual& a, const Individual& b) {
	return a.fitness > b.fitness;
}

// Everyone plays the same games, so the comparison is fair. The dice are new every time, otherwise the elites
// would stay at the top only because they once had lucky dice. Sorts the individuals, best first.
static void evaluate(vector<Individual>& individuals, const Individual& champion, int gameCount, uint8_t depth, uint16_t maxTurns) {
	int half = gameCount / 2;
	unsigned manualSeed = takeSeeds(half);
	unsigned championSeed = takeSeeds(half);
	WeightedEvaluator manualEvaluator(MANUAL_WEIGHTS);
	WeightedEvaluator championEvaluator(toWeights(champion));
	ExpectiminimaxPlayer manualPlayer(manualEvaluator, depth, maxTurns);
	ExpectiminimaxPlayer championPlayer(championEvaluator, depth, maxTurns);

	for (Individual& individual : individuals) {
		WeightedEvaluator evaluator(toWeights(individual));
		ExpectiminimaxPlayer player(evaluator, depth, maxTurns);
		individual.winRateAgainstManual = winRate(player, manualPlayer, half, manualSeed);
		individual.winRateAgainstChampion = winRate(player, championPlayer, half, championSeed);
		individual.fitness = (individual.winRateAgainstManual + individual.winRateAgainstChampion) / 2;
	}
	stable_sort(individuals.begin(), individuals.end(), hasHigherFitness);
}

static Individual randomIndividual() {
	Individual individual;
	for (int i = 0; i < GENE_COUNT; i++) {
		individual.genes.push_back(randomBetween(0, MAX_GENE));
	}
	return individual;
}

// Selection: picks TOURNAMENT_SIZE random individuals and returns the best of them. No new games are played.
static const Individual& tournament(const vector<Individual>& population) {
	int best = rng() % population.size();
	for (int round = 1; round < TOURNAMENT_SIZE; round++) {
		int contender = rng() % population.size();
		if (population[contender].fitness > population[best].fitness)
			best = contender;
	}
	return population[best];
}

// For every gene of the first child a coin decides which parent it comes from. This keeps the population diverse.
// The second child gets the average of the parents. Good parents are often good only by luck, and each one is wrong
// in a different way, so the average is usually closer to the best weights than either of them.
static void crossover(const Individual& parent1, const Individual& parent2, Individual& child1, Individual& child2) {
	child1.genes.resize(GENE_COUNT);
	child2.genes.resize(GENE_COUNT);
	for (int i = 0; i < GENE_COUNT; i++) {
		child1.genes[i] = rng() % 2 == 0 ? parent1.genes[i] : parent2.genes[i];
		child2.genes[i] = (parent1.genes[i] + parent2.genes[i]) / 2;
	}
}

// Every gene moves with this chance, up or down by at most step. This is where really new values come from:
// crossover never leaves the space between the parents. The gene may leave its limits; repair() fixes that later.
static void mutate(Individual& individual, double chance, double step) {
	for (int i = 0; i < GENE_COUNT; i++) {
		if (randomBetween(0, 1) < chance)
			individual.genes[i] += randomBetween(-step, step);
	}
}

// Puts every gene back inside its limits. A gene is never negative, so every weight keeps the sign of the manual one.
static void repair(Individual& individual) {
	for (double& gene : individual.genes) {
		gene = clamp(gene, 0.0, MAX_GENE);
	}
}

// Goes evenly from first (in generation 1) to last (in the last generation).
static double fade(double first, double last, int generation) {
	double progress = (double)(generation - 1) / (GENERATIONS - 1);
	return first + (last - first) * progress;
}

// One generation: the elites survive, the rest are children of selected parents. The population is sorted, best first.
static vector<Individual> nextGeneration(const vector<Individual>& population, int generation) {
	double chance = fade(FIRST_CHANCE, LAST_CHANCE, generation);
	double step = fade(FIRST_STEP, LAST_STEP, generation);
	vector<Individual> next(population.begin(), population.begin() + ELITE_COUNT);

	while (next.size() < population.size()) {
		const Individual& parent1 = tournament(population);
		const Individual& parent2 = tournament(population);
		Individual child1, child2;
		crossover(parent1, parent2, child1, child2);
		mutate(child1, chance, step);
		mutate(child2, chance, step);
		repair(child1);
		repair(child2);

		next.push_back(child1);
		if (next.size() < population.size()) // no room for the second child
			next.push_back(child2);
	}
	return next;
}

static bool beatsChampion(const Individual& challenger, const Individual& champion, uint8_t depth) {
	WeightedEvaluator challengerEvaluator(toWeights(challenger));
	WeightedEvaluator championEvaluator(toWeights(champion));
	ExpectiminimaxPlayer challengerPlayer(challengerEvaluator, depth, TRAINING_TURNS);
	ExpectiminimaxPlayer championPlayer(championEvaluator, depth, TRAINING_TURNS);
	return winRate(challengerPlayer, championPlayer, DECISIVE_GAME_COUNT, takeSeeds(DECISIVE_GAME_COUNT)) > 0.5;
}

static void writeHeader(ostream& log) {
	log << "generation,average_fitness,average_against_manual,champion_from,"
		<< "best_fitness,best_against_manual,w1,w2,w3,w4,w5,w6,w7" << endl;
}

static void writeIndividual(ostream& log, const Individual& individual) {
	log << individual.fitness << "," << individual.winRateAgainstManual;
	for (double weight : toWeights(individual)) {
		log << "," << weight;
	}
	log << endl; // endl also saves the line at once, so a stopped run keeps what it has done
}

// championGeneration is when the current champion was found, 0 means the manual weights.
static void writeGeneration(ostream& log, int generation, const vector<Individual>& population, int championGeneration) {
	double fitnessSum = 0;
	double againstManualSum = 0;
	for (const Individual& individual : population) {
		fitnessSum += individual.fitness;
		againstManualSum += individual.winRateAgainstManual;
	}
	log << generation << "," << fitnessSum / population.size() << "," << againstManualSum / population.size() << ","
		<< championGeneration << ",";
	writeIndividual(log, population[0]);
}

// The best of the last generation may only be the luckiest. So the first few and the champion play again with new dice,
// this time with the full search, because this is how the agent will play.
static Individual chooseWinner(const vector<Individual>& population, const Individual& champion, uint8_t depth, ostream& log) {
	vector<Individual> finalists(population.begin(), population.begin() + FINALIST_COUNT);
	finalists.push_back(champion);
	evaluate(finalists, champion, DECISIVE_GAME_COUNT, depth, ALL_TURNS);
	for (const Individual& finalist : finalists) {
		log << "# finalist,";
		writeIndividual(log, finalist);
	}
	return finalists[0];
}

vector<double> geneticAlgorithm(uint8_t depth, int gamesPerIndividual, unsigned seed, ostream& log) {
	rng.seed(seed);
	nextSeed = seed * 1000000;

	vector<Individual> population;
	for (int i = 0; i < POPULATION_SIZE; i++) {
		population.push_back(randomIndividual());
	}
	Individual champion;
	champion.genes.assign(GENE_COUNT, 1); // exactly the manual weights
	int championGeneration = 0;

	writeHeader(log);
	for (int generation = 1; generation <= GENERATIONS; generation++) {
		if (generation > 1)
			population = nextGeneration(population, generation);
		evaluate(population, champion, gamesPerIndividual, depth, TRAINING_TURNS);
		writeGeneration(log, generation, population, championGeneration);

		if (generation % CHAMPION_PERIOD == 0 && beatsChampion(population[0], champion, depth)) {
			champion = population[0];
			championGeneration = generation;
		}
	}
	return toWeights(chooseWinner(population, champion, depth, log));
}
