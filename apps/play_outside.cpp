#include "../ai/evaluation/BetaEvaluator.h"
#include "../ai/evaluation/betaWeights.h"
#include "../ai/games/playGame.h"
#include "../ai/players/ExpectiminimaxPlayer.h"
#include "../ai/players/OutsidePlayer.h"
#include <iostream>
#include <string>
using namespace std;

// Beta Yuli against a player from another program. It is started by that program, see ml/play_sage.py.
// The output is a question for every turn of the opponent and at the end "won" with the number of our wins.
int main(int argc, char* argv[]) {
	if (argc != 4) {
		cerr << "Usage: play_outside <depth> <games> <first seed>\n";
		return 1;
	}
	int depth = stoi(argv[1]);
	int games = stoi(argv[2]);
	int firstSeed = stoi(argv[3]);

	BetaEvaluator evaluator(BETA_WEIGHTS);
	ExpectiminimaxPlayer beta(evaluator, depth);
	OutsidePlayer opponent;
	int wins = 0;
	for (int i = 0; i < games; i++) {
		mt19937 rng(firstSeed + i / 2); // two games with the same dice, and each player starts one of them
		if (playGame(beta, opponent, i % 2, rng) == 0)
			wins++;
	}
	cout << "won " << wins << endl;
}
