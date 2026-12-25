#include "../ai/evaluation/BetaEvaluator.h"
#include "../ai/evaluation/betaWeights.h"
#include "../ai/evaluation/manualWeights.h"
#include "../ai/games/winRate.h"
#include "../ai/genetic/geneticWeights.h"
#include "../ai/players/ExpectiminimaxPlayer.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

// Returns nullptr if there is no evaluation with this name.
static const Evaluator* findEvaluator(const string& name) {
	static const WeightedEvaluator alpha(MANUAL_WEIGHTS);
	static const WeightedEvaluator genetic(GENETIC_WEIGHTS);
	static const BetaEvaluator beta(BETA_WEIGHTS);

	if (name == "alpha")
		return &alpha;
	if (name == "genetic")
		return &genetic;
	if (name == "beta")
		return &beta;
	return nullptr;
}

// Is one player stronger than another? They differ in the evaluation, in the depth or in both.
// The first seed must be one that nothing has used before, otherwise the dice are not new.
int main(int argc, char* argv[]) {
	if (argc != 8) {
		cerr << "Usage: tournament <player> <depth> <opponent> <depth> <games> <first seed> <output file>\n"
			<< "The players are alpha, genetic and beta.\n";
		return 1;
	}
	string name = argv[1], opponentName = argv[3];
	int depth = stoi(argv[2]), opponentDepth = stoi(argv[4]);
	int games = stoi(argv[5]);
	int firstSeed = stoi(argv[6]);
	const Evaluator* evaluator = findEvaluator(name);
	const Evaluator* opponentEvaluator = findEvaluator(opponentName);
	if (!evaluator || !opponentEvaluator) {
		cerr << "The players are alpha, genetic and beta.\n";
		return 1;
	}
	ofstream file(argv[7]);
	if (!file) {
		cerr << "Cannot write to " << argv[7] << "\n";
		return 1;
	}

	ExpectiminimaxPlayer player(*evaluator, depth);
	ExpectiminimaxPlayer opponent(*opponentEvaluator, opponentDepth);
	double rate = winRate(player, opponent, games, firstSeed);
	// Between two equal players the result stays this close to 50% in 95 of 100 tournaments.
	double luck = 1.96 * sqrt(0.25 / games);

	file << "# tournament " << name << " " << depth << " " << opponentName << " " << opponentDepth << " " << games << " " << firstSeed << "\n";
	file << "player,depth,opponent,opponent_depth,games,wins,win_rate,luck\n";
	file << name << "," << depth << "," << opponentName << "," << opponentDepth << ","
		<< games << "," << round(rate * games) << "," << rate << "," << luck << "\n";
	cout << name << " with depth " << depth << " won " << 100 * rate << "% of " << games << " games against "
		<< opponentName << " with depth " << opponentDepth << ". To be stronger it needs more than " << 50 + 100 * luck << "%.\n";
}
