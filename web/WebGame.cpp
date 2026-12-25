#include "WebGame.h"
#include "../ai/evaluation/BetaEvaluator.h"
#include "../ai/evaluation/betaWeights.h"
#include "../ai/evaluation/manualWeights.h"
#include "../ai/players/ExpectiminimaxPlayer.h"
#include "../ai/players/RandomPlayer.h"
#include <algorithm>
using namespace std;

static uint8_t destination(uint8_t from, uint8_t die) {
	return from > die ? from - die : FINISHED_INDEX;
}

static bool isLegalTurn(const Game& game, const Position& position) {
	for (const Turn& turn : game.getLegalTurns()) {
		if (turn.position == position)
			return true;
	}
	return false;
}

WebGame::WebGame(int firstPlayer, unsigned seed, const Position& start) : game(firstPlayer, start), gameBeforeLastTurn(game), rng(seed) {
	startTurn();
}

void WebGame::startTurn() {
	Step first;
	first.position = game.getPosition();
	if (game.isRolled()) {
		first.diceLeft = { game.getDie1(), game.getDie2() };
		if (game.getDie1() == game.getDie2())
			first.diceLeft.assign(4, game.getDie1());
	}
	steps = { first };
}

bool WebGame::roll() {
	if (!game.roll(rng))
		return false;
	startTurn();
	return true;
}

bool WebGame::setDice(int die1, int die2) {
	if (!game.setDice(die1, die2))
		return false;
	startTurn();
	return true;
}

// A single move is allowed only if the turn can still be finished legally after it.
// This is how "play as many dice as possible" works for a person who moves checker by checker.
bool WebGame::canBecomeLegalTurn(const Step& step) const {
	if (isLegalTurn(game, step.position))
		return true;
	for (uint8_t die : step.diceLeft) {
		for (uint8_t from = 1; from <= HIT_INDEX; from++) {
			Step next;
			if (tryMove(step, from, die, next))
				return true;
		}
	}
	return false;
}

// Plays one die from the given step. Returns false if the move is forbidden.
bool WebGame::tryMove(const Step& step, uint8_t from, uint8_t die, Step& result) const {
	result = step;
	if (!result.position.move(game.getCurrentPlayer(), from, die))
		return false;
	result.diceLeft.erase(find(result.diceLeft.begin(), result.diceLeft.end(), die));
	return canBecomeLegalTurn(result);
}

bool WebGame::move(int from, int to) {
	vector<uint8_t> dice = steps.back().diceLeft;
	sort(dice.begin(), dice.end()); // when two dice can take the same checker off, the smaller one is enough
	for (uint8_t die : dice) {
		Step next;
		if (from >= 1 && from <= HIT_INDEX && destination(from, die) == to && tryMove(steps.back(), from, die, next)) {
			next.from = from;
			next.to = to;
			steps.push_back(next);
			if (next.position.hasWon(game.getCurrentPlayer()))
				endTurn(); // nothing is left to think about
			return true;
		}
	}
	return false;
}

bool WebGame::undo() {
	if (steps.size() == 1)
		return false;
	steps.pop_back();
	return true;
}

bool WebGame::canEndTurn() const {
	return isLegalTurn(game, steps.back().position);
}

bool WebGame::endTurn() {
	uint8_t player = game.getCurrentPlayer();
	Game before = game;
	if (!game.play(steps.back().position))
		return false;
	gameBeforeLastTurn = before;
	double value = WeightedEvaluator(MANUAL_WEIGHTS).evaluate(game.getPosition(), player);
	history.push_back({ player, steps, player == 0 ? value : -value });
	startTurn();
	return true;
}

WebGame WebGame::copyBeforeLastTurn() const {
	WebGame copy = *this;
	copy.game = gameBeforeLastTurn;
	copy.history.clear();
	copy.startTurn();
	return copy;
}

const Position& WebGame::getPosition() const {
	return steps.back().position;
}

static string toJson(const vector<int>& numbers) {
	string text;
	for (int number : numbers)
		text += (text.empty() ? "" : ",") + to_string(number);
	return "[" + text + "]";
}

static string toJson(bool value) {
	return value ? "true" : "false";
}

// The checkers of both players.
static string checkersToJson(const Position& position) {
	const uint8_t (&board)[2][26] = position.checkers;
	return "[" + toJson(vector<int>(board[0], board[0] + 26)) + "," + toJson(vector<int>(board[1], board[1] + 26)) + "]";
}

string WebGame::chooseComputerTurn(const string& computer, int depth) {
	if (!game.isRolled())
		return "[]";
	WeightedEvaluator alphaEvaluator(MANUAL_WEIGHTS);
	BetaEvaluator betaEvaluator(BETA_WEIGHTS);
	Turn turn;
	if (computer == "random")
		turn = RandomPlayer(rng).chooseTurn(game);
	else if (computer == "alpha")
		turn = ExpectiminimaxPlayer(alphaEvaluator, depth).chooseTurn(game);
	else if (computer == "beta")
		turn = ExpectiminimaxPlayer(betaEvaluator, depth).chooseTurn(game);
	string moves;
	for (int i = 0; i < turn.moveCount; i++) {
		const Move& move = turn.moves[i];
		moves += (moves.empty() ? "" : ",") + toJson({ move.from, destination(move.from, move.die) });
	}
	return "[" + moves + "]";
}

string WebGame::getState() const {
	const Step& now = steps.back();
	string moves;
	for (uint8_t from = 1; from <= HIT_INDEX; from++) {
		for (uint8_t die : now.diceLeft) {
			Step next;
			if (tryMove(now, from, die, next))
				moves += (moves.empty() ? "" : ",") + toJson({ from, destination(from, die) });
		}
	}

	const vector<uint8_t>& dice = steps.front().diceLeft;
	return "{\"checkers\":" + checkersToJson(now.position)
		+ ",\"currentPlayer\":" + to_string(game.getCurrentPlayer())
		+ ",\"dice\":" + toJson(vector<int>(dice.begin(), dice.end()))
		+ ",\"diceLeft\":" + toJson(vector<int>(now.diceLeft.begin(), now.diceLeft.end()))
		+ ",\"moves\":[" + moves + "]"
		+ ",\"canUndo\":" + toJson(steps.size() > 1)
		+ ",\"canEndTurn\":" + toJson(canEndTurn())
		+ ",\"winner\":" + (game.isOver() ? to_string(game.getWinner()) : "null")
		+ ",\"isGammon\":" + toJson(game.isGammonWin()) + "}";
}

string WebGame::getHistory() const {
	string turns;
	for (const PlayedTurn& turn : history) {
		const vector<uint8_t>& dice = turn.steps.front().diceLeft;
		string moves;
		for (size_t i = 1; i < turn.steps.size(); i++)
			moves += (moves.empty() ? "" : ",") + toJson({ turn.steps[i].from, turn.steps[i].to });
		turns += (turns.empty() ? "" : ",") + ("{\"player\":" + to_string(turn.player))
			+ ",\"dice\":" + toJson(vector<int>(dice.begin(), dice.end()))
			+ ",\"moves\":[" + moves + "]"
			+ ",\"before\":" + checkersToJson(turn.steps.front().position)
			+ ",\"after\":" + checkersToJson(turn.steps.back().position)
			+ ",\"value\":" + to_string(turn.value) + "}";
	}
	return "[" + turns + "]";
}
