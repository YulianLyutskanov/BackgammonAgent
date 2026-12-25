#include "winRate.h"
#include "playGame.h"
#include <random>
#include <thread>
#include <vector>
using namespace std;

const int THREAD_COUNT = 8; // the result does not depend on it, because every pair of games has its own seed

// Returns how many of the two games the first player won: 0, 1 or 2.
static int playPair(Player& player, Player& opponent, unsigned seed) {
	mt19937 dice(seed);
	mt19937 sameDice(seed);
	int wins = 0;
	if (playGame(player, opponent, 0, dice) == 0)
		wins++;
	if (playGame(opponent, player, 0, sameDice) == 1)
		wins++;
	return wins;
}

double winRate(Player& player, Player& opponent, int gameCount, unsigned firstSeed) {
	int pairCount = gameCount / 2;
	vector<int> wins(THREAD_COUNT, 0); // every thread adds only to its own number

	// Thread t plays the pairs t, t + THREAD_COUNT, t + 2 * THREAD_COUNT and so on.
	auto playShare = [&](int t) {
		for (int pair = t; pair < pairCount; pair += THREAD_COUNT) {
			wins[t] += playPair(player, opponent, firstSeed + pair);
		}
	};

	vector<thread> threads;
	for (int t = 0; t < THREAD_COUNT; t++) {
		threads.push_back(thread(playShare, t));
	}
	int allWins = 0;
	for (int t = 0; t < THREAD_COUNT; t++) {
		threads[t].join(); // waits until this thread has finished
		allWins += wins[t];
	}
	return (double)allWins / (2 * pairCount);
}
