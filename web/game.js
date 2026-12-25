// The only file that talks to the game. The rules are in C++: engine.js is our C++ code compiled for the browser.
// A game on a server would need changes only here, because the page uses nothing but these functions and the state.

let engine;
let game;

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

// The moves that the computer wants to play now: [[from, to], ...]. Depth 0 plays randomly.
function chooseComputerTurn(depth) {
	return JSON.parse(game.chooseComputerTurn(depth));
}

function undo() {
	game.undo();
}

function endTurn() {
	game.endTurn();
}
