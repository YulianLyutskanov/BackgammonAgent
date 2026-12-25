#include "geneticSteps.h"
using namespace std;

double randomBetween(double low, double high, mt19937& rng) {
	return low + (high - low) * rng() / rng.max();
}

vector<double> mixGenes(const vector<double>& parent1, const vector<double>& parent2, mt19937& rng) {
	vector<double> child;
	for (size_t i = 0; i < parent1.size(); i++) {
		child.push_back(rng() % 2 == 0 ? parent1[i] : parent2[i]);
	}
	return child;
}

vector<double> averageGenes(const vector<double>& parent1, const vector<double>& parent2) {
	vector<double> child;
	for (size_t i = 0; i < parent1.size(); i++) {
		child.push_back((parent1[i] + parent2[i]) / 2);
	}
	return child;
}

void mutate(vector<double>& genes, double chance, double step, mt19937& rng) {
	for (double& gene : genes) {
		if (randomBetween(0, 1, rng) < chance)
			gene += randomBetween(-step, step, rng);
	}
}

double fade(double first, double last, int generation, int generationCount) {
	double progress = (double)(generation - 1) / (generationCount - 1);
	return first + (last - first) * progress;
}
