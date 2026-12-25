// The only file that talks to the game. The rules are in C++: engine.js is our C++ code compiled for the browser.
// A game on a server would need changes only here, because the page uses nothing but these functions and the state.

let engine;
let game;
let waitingGame = null; // the real game, while the person tries another turn in a copy

async function loadEngine() {
	engine = await createEngine();
}

function newGame(firstPlayer) {
	if (game)
		game.delete(); // C++ objects are not freed automatically
	const seed = crypto.getRandomValues(new Uint32Array(1))[0];
	game = new engine.WebGame(firstPlayer, seed);
}

// See WebGame::getState. Points are numbered from the side of their owner: 0 is finished, 25 is hit.
function getState() {
	return JSON.parse(game.getState());
}

// The finished turns, see WebGame::getHistory.
function getHistory() {
	return JSON.parse(game.getHistory());
}

function roll() {
	game.roll();
}

function move(from, to) {
	game.move(from, to);
}

// The moves that the computer wants to play now: [[from, to], ...]. Its name is "random", "alpha" or "beta".
function chooseComputerTurn(name, depth) {
	return JSON.parse(game.chooseComputerTurn(name, depth));
}

function undo() {
	game.undo();
}

function endTurn() {
	game.endTurn();
}

// From now on everything happens in a copy that stands before the last finished turn, with the same dice.
function startCopy() {
	waitingGame = game;
	game = waitingGame.copyBeforeLastTurn();
}

// Throws the copy away. The real game continues exactly where it was.
function returnToGame() {
	game.delete();
	game = waitingGame;
	waitingGame = null;
}
