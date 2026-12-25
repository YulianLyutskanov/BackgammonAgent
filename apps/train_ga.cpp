#include "../ai/genetic/geneticAlgorithm.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

// Searches for weights with the genetic algorithm and saves how it went.
int main(int argc, char* argv[]) {
	if (argc != 5) {
		cerr << "Usage: train_ga <depth> <games per individual> <seed> <output file>\n";
		return 1;
	}
	int depth = stoi(argv[1]);
	int gamesPerIndividual = stoi(argv[2]);
	int seed = stoi(argv[3]);
	ofstream file(argv[4]);
	if (!file) {
		cerr << "Cannot write to " << argv[4] << "\n";
		return 1;
	}
	file << "# train_ga " << depth << " " << gamesPerIndividual << " " << seed << endl;
	cout << "Training, one line per generation goes to " << argv[4] << endl;

	auto startTime = chrono::steady_clock::now();
	vector<double> weights = geneticAlgorithm(depth, gamesPerIndividual, seed, file);
	auto elapsed = chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - startTime).count();

	cout << "Finished in " << elapsed << " seconds. The weights of x1 to x7 are:\n";
	for (double weight : weights) {
		cout << weight << " ";
	}
	cout << "\n";
}
