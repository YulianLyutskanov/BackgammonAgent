#include "../ai/genetic/betaGeneticAlgorithm.h"
#include "../ai/genetic/geneticAlgorithm.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

// Searches for weights with a genetic algorithm and saves how it went: for Alpha Yuli, or for Beta Yuli with "beta" at the end.
int main(int argc, char* argv[]) {
	bool isBeta = argc == 6 && string(argv[5]) == "beta";
	if (argc != 5 && !isBeta) {
		cerr << "Usage: train_ga <depth> <games per individual> <seed> <output file> [beta]\n";
		return 1;
	}
	int depth = stoi(argv[1]);
	int gamesPerIndividual = stoi(argv[2]);
	unsigned seed = stoul(argv[3]);
	ofstream file(argv[4]);
	if (!file) {
		cerr << "Cannot write to " << argv[4] << "\n";
		return 1;
	}
	file << "# train_ga " << depth << " " << gamesPerIndividual << " " << seed << (isBeta ? " beta" : "") << endl;
	cout << "Training, every generation goes to " << argv[4] << endl;

	auto startTime = chrono::steady_clock::now();
	vector<double> weights = isBeta ? betaGeneticAlgorithm(depth, gamesPerIndividual, seed, file)
		: geneticAlgorithm(depth, gamesPerIndividual, seed, file);
	auto elapsed = chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - startTime).count();

	cout << "Finished in " << elapsed << " seconds. The weights, from x1 on, are:\n";
	for (double weight : weights) {
		cout << weight << " ";
	}
	cout << "\n";
}
