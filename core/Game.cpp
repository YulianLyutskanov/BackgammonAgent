#include "Game.h"
using namespace std;

Game::Game(uint8_t firstPlayer, const Position& start) : position(start), currentPlayer(firstPlayer) {
}

bool Game::roll(mt19937& rng) {
	uint8_t newDie1, newDie2;
	do {
		newDie1 = rng() % 6 + 1;
		newDie2 = rng() % 6 + 1;
	} while (isFirstRoll && newDie1 == newDie2); // a game never starts with a double
	return setDice(newDie1, newDie2);
}

bool Game::setDice(uint8_t newDie1, uint8_t newDie2) {
	if (isOver() || isRolled())
		return false;
	if (newDie1 < 1 || newDie1 > 6 || newDie2 < 1 || newDie2 > 6)
		return false;
	if (isFirstRoll && newDie1 == newDie2)
		return false;

	die1 = newDie1;
	die2 = newDie2;
	isFirstRoll = false;
	legalTurns = position.legalTurns(currentPlayer, die1, die2);
	return true;
}

bool Game::play(const Position& next) {
	for (const Turn& turn : legalTurns) {
		if (turn.position == next) {
			position = next;
			die1 = die2 = 0;
			legalTurns.clear();
			currentPlayer = !currentPlayer;
			return true;
		}
	}
	return false;
}

bool Game::isRolled() const {
	return die1 != 0;
}

bool Game::isOver() const {
	return position.hasWon(0) || position.hasWon(1);
}

uint8_t Game::getWinner() const {
	return position.hasWon(0) ? 0 : 1;
}

bool Game::isGammonWin() const {
	return isOver() && position.checkers[!getWinner()][FINISHED_INDEX] == 0;
}

const Position& Game::getPosition() const {
	return position;
}

uint8_t Game::getCurrentPlayer() const {
	return currentPlayer;
}

uint8_t Game::getDie1() const {
	return die1;
}

uint8_t Game::getDie2() const {
	return die2;
}

const vector<Turn>& Game::getLegalTurns() const {
	return legalTurns;
}
