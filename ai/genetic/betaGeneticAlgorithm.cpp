#include "betaGeneticAlgorithm.h"
#include "../evaluation/BetaEvaluator.h"
#include "../evaluation/betaWeights.h"
#include "../games/winRate.h"
#include "../players/ExpectiminimaxPlayer.h"
#include "geneticSteps.h"
#include <algorithm>
#include <random>
using namespace std;

const int POPULATION_SIZE = 80;
const int GENERATIONS = 40;
const int TOURNAMENT_SIZE = 3; // bigger = stronger pressure towards the best individuals
const int ELITE_COUNT = 10;    // the best individuals that survive unchanged into the next generation

const int GENE_COUNT = 8;      // x2 to x9
const double MAX_GENE = 3;     // with it no unfinished board is worth more than 673, and a won game is worth 1000
const int X3_GENE = 1;         // closed points outside home: the only weight that may change its sign
const double MIN_X3_GENE = -1;

// Mutation gets weaker from the first generation to the last: first search widely, then only polish.
const double FIRST_CHANCE = 1; // every gene of a child changes
const double LAST_CHANCE = 1.0 / GENE_COUNT; // on average one gene changes
const double FIRST_STEP = 2;   // the biggest change of a gene
const double LAST_STEP = 0.1;

const uint16_t TRAINING_TURNS = 3; // search only the 3 most promising turns, about 5 times faster
const int FINALIST_COUNT = 3;
const int FINAL_GAME_COUNT = 20000;

struct BetaIndividual {
	vector<double> genes; // genes[i] = how many times the weight in BETA_WEIGHTS, so all genes have the same scale
	double wins = 0;      // in all its games so far
	int games = 0;

	double getWinRate() const { return wins / games; }
};

static mt19937 rng;       // only for the algorithm, the games have their own dice
static unsigned nextSeed; // the first dice that nobody has played with

static double lowestGene(int i) {
	return i == X3_GENE ? MIN_X3_GENE : 0;
}

static vector<double> toWeights(const BetaIndividual& individual) {
	vector<double> weights = BETA_WEIGHTS;
	for (int i = 0; i < GENE_COUNT; i++) {
		weights[i + 1] *= individual.genes[i]; // weights[0] is for x1 and stays -1
	}
	return weights;
}

static bool hasHigherWinRate(const BetaIndividual& a, const BetaIndividual& b) {
	return a.getWinRate() > b.getWinRate();
}

// Everyone plays with the same new dice, so the comparison is fair. The new games are added to the old ones, which only
// the survivors have. Sorts the individuals, best first.
static void evaluate(vector<BetaIndividual>& individuals, int gameCount, uint8_t depth, uint16_t maxTurns) {
	BetaEvaluator manualEvaluator(BETA_WEIGHTS);
	ExpectiminimaxPlayer manualPlayer(manualEvaluator, depth, maxTurns);

	for (BetaIndividual& individual : individuals) {
		BetaEvaluator evaluator(toWeights(individual));
		ExpectiminimaxPlayer player(evaluator, depth, maxTurns);
		individual.wins += gameCount * winRate(player, manualPlayer, gameCount, nextSeed);
		individual.games += gameCount;
	}
	nextSeed += gameCount; // more than enough, because a pair of games shares one seed
	stable_sort(individuals.begin(), individuals.end(), hasHigherWinRate);
}

static BetaIndividual randomIndividual() {
	BetaIndividual individual;
	for (int i = 0; i < GENE_COUNT; i++) {
		individual.genes.push_back(randomBetween(lowestGene(i), MAX_GENE, rng));
	}
	return individual;
}

// Selection: picks TOURNAMENT_SIZE random individuals and returns the best of them.
// The population is sorted, so the best is the one with the smallest index.
static const BetaIndividual& tournament(const vector<BetaIndividual>& population) {
	int best = rng() % population.size();
	for (int round = 1; round < TOURNAMENT_SIZE; round++) {
		int contender = rng() % population.size();
		best = min(best, contender);
	}
	return population[best];
}

// Puts every gene back inside its limits.
static void repair(BetaIndividual& individual) {
	for (int i = 0; i < GENE_COUNT; i++) {
		individual.genes[i] = clamp(individual.genes[i], lowestGene(i), MAX_GENE);
	}
}

// One generation: the elites survive with their games, the rest are children of selected parents and start from zero.
static vector<BetaIndividual> nextGeneration(const vector<BetaIndividual>& population, int generation) {
	double chance = fade(FIRST_CHANCE, LAST_CHANCE, generation, GENERATIONS);
	double step = fade(FIRST_STEP, LAST_STEP, generation, GENERATIONS);
	vector<BetaIndividual> next(population.begin(), population.begin() + ELITE_COUNT);

	while (next.size() < population.size()) {
		const BetaIndividual& parent1 = tournament(population);
		const BetaIndividual& parent2 = tournament(population);
		BetaIndividual child; // a coin decides how the parents are crossed
		if (rng() % 2 == 0)
			child.genes = mixGenes(parent1.genes, parent2.genes, rng);
		else
			child.genes = averageGenes(parent1.genes, parent2.genes);
		mutate(child.genes, chance, step, rng);
		repair(child);
		next.push_back(child);
	}
	return next;
}

static void writeIndividual(ostream& log, const BetaIndividual& individual) {
	log << individual.getWinRate() << "," << individual.games;
	for (double weight : toWeights(individual)) {
		log << "," << weight;
	}
	log << "\n";
}

static void writeGeneration(ostream& log, int generation, const vector<BetaIndividual>& population) {
	for (const BetaIndividual& individual : population) {
		log << generation << ",";
		writeIndividual(log, individual);
	}
	log.flush(); // saves the generation at once, so a stopped run keeps what it has done
}

// The best of the last generation may only be the luckiest. So the first few play again: only the new games count,
// and this time with the full search, because this is how the agent will play.
static BetaIndividual chooseWinner(const vector<BetaIndividual>& population, uint8_t depth, ostream& log) {
	vector<BetaIndividual> finalists(population.begin(), population.begin() + FINALIST_COUNT);
	for (BetaIndividual& finalist : finalists) {
		finalist.wins = 0;
		finalist.games = 0;
	}
	evaluate(finalists, FINAL_GAME_COUNT, depth, ALL_TURNS);
	for (const BetaIndividual& finalist : finalists) {
		log << "# finalist,";
		writeIndividual(log, finalist);
	}
	return finalists[0];
}

vector<double> betaGeneticAlgorithm(uint8_t depth, int gamesPerIndividual, unsigned seed, ostream& log) {
	rng.seed(seed);
	nextSeed = seed * 1000000;

	vector<BetaIndividual> population;
	for (int i = 0; i < POPULATION_SIZE; i++) {
		population.push_back(randomIndividual());
	}

	log << "generation,win_rate,games,w1,w2,w3,w4,w5,w6,w7,w8,w9\n";
	for (int generation = 1; generation <= GENERATIONS; generation++) {
		if (generation > 1)
			population = nextGeneration(population, generation);
		evaluate(population, gamesPerIndividual, depth, TRAINING_TURNS);
		writeGeneration(log, generation, population);
	}
	return toWeights(chooseWinner(population, depth, log));
}
