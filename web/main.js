// Connects the buttons and the clicks on the board with the game.

const COLORS = ["White", "Black"];
const COMPUTER_NAMES = ["Random player", "Alpha Yuli, depth 1", "Alpha Yuli, depth 2"]; // by depth

const statusText = document.getElementById("status");
const undoButton = document.getElementById("undo");
const rollButton = document.getElementById("roll");
const endTurnButton = document.getElementById("endTurn");
const newGameDialog = document.getElementById("newGameDialog");
const newGameForm = newGameDialog.querySelector("form");

let computer = null; // { player, depth, pause }: its side, how far it looks and the milliseconds between its steps; null for two people
let selected = null; // the point of the chosen checker
let gameNumber = 0;  // tells a computer turn that its game was replaced by a new one

function getName(player, computer) {
	if (computer === null)
		return COLORS[player];
	return `${COLORS[player]} (${player === computer.player ? COMPUTER_NAMES[computer.depth] : "you"})`;
}

function isComputerTurn(state) {
	return computer !== null && state.currentPlayer === computer.player && state.winner === null;
}

function describe(state) {
	if (state.winner !== null)
		return `${getName(state.winner, computer)} wins${state.isGammon ? " with a gammon" : ""}!`;
	const name = getName(state.currentPlayer, computer);
	if (state.dice.length === 0)
		return `${name}: roll the dice`;
	if (state.moves.length === 0 && !state.canUndo)
		return `${name}: no legal moves`;
	if (isComputerTurn(state))
		return `${name} is playing`;
	if (state.moves.length === 0)
		return `${name}: end the turn`;
	return selected === null ? `${name}: choose a checker` : `${name}: choose where to move`;
}

function draw() {
	const state = getState();
	const isOver = state.winner !== null;
	const isRolled = state.dice.length > 0;
	const isLocked = isOver || isComputerTurn(state);
	page.classList.toggle("review", isOver); // shows the evaluation in place of the buttons for playing
	if (isOver)
		drawReview();
	else
		drawBoard(state, selected);
	statusText.textContent = describe(state);
	for (let player = 0; player < 2; player++) {
		document.getElementById("player" + player).classList.toggle("current", !isOver && player === state.currentPlayer);
		document.getElementById("name" + player).textContent = getName(player, computer);
	}
	undoButton.disabled = isLocked || !state.canUndo;
	rollButton.hidden = isRolled;
	rollButton.disabled = isLocked;
	endTurnButton.hidden = !isRolled;
	endTurnButton.disabled = isLocked || !state.canEndTurn;
}

// Every action ends the same way: nothing is selected, the board is drawn, and the computer plays if it is its turn.
function act(action) {
	action();
	selected = null;
	draw();
	const state = getState();
	if (isComputerTurn(state) && state.dice.length === 0)
		playComputerTurn();
}

// Shows the turn step by step. Stops if a new game starts in the meantime.
async function playComputerTurn() {
	const number = gameNumber;
	const pause = () => new Promise(resolve => setTimeout(resolve, computer.pause));

	roll();
	draw();
	await pause();
	if (number !== gameNumber)
		return;

	for (const [from, to] of chooseComputerTurn(computer.depth)) {
		drawBoard({ ...getState(), moves: [[from, to]] }, from); // highlights only this move
		await pause();
		if (number !== gameNumber)
			return;
		move(from, to);
		draw();
		await pause();
		if (number !== gameNumber)
			return;
	}
	act(endTurn);
}

function clickPoint(point) {
	const state = getState();
	if (isComputerTurn(state))
		return;
	if (state.moves.some(([from, to]) => from === selected && to === point)) {
		act(() => move(selected, point));
		return;
	}
	const canMove = state.moves.some(([from]) => from === point);
	selected = canMove && point !== selected ? point : null;
	draw();
}

svg.addEventListener("click", event => {
	if (event.target.dataset.point !== undefined)
		clickPoint(Number(event.target.dataset.point));
});
undoButton.addEventListener("click", () => act(undo));
rollButton.addEventListener("click", () => act(roll));
endTurnButton.addEventListener("click", () => act(endTurn));

// Space presses whichever of "Roll dice" and "End turn" is shown. If it is disabled, nothing happens.
document.addEventListener("keydown", event => {
	if (event.code !== "Space" || document.querySelector("dialog[open]"))
		return;
	event.preventDefault(); // otherwise Space would press the last clicked button, for example Undo
	if (!event.repeat)
		(rollButton.hidden ? endTurnButton : rollButton).click();
});

// The names beside the board follow its sides.
function flip() {
	flipBoard();
	const turn = document.getElementById("turn");
	turn.before(document.getElementById("player" + (1 - bottomPlayer)));
	turn.after(document.getElementById("player" + bottomPlayer));
}

document.getElementById("flip").addEventListener("click", () => {
	flip();
	draw();
});

function askForNewGame() {
	newGameDialog.returnValue = "";
	newGameDialog.showModal();
}

function startGame(newComputer, first) {
	computer = newComputer;
	gameNumber++;
	reviewedTurn = Infinity; // after the game its last turn is shown first
	if (computer !== null && bottomPlayer === computer.player)
		flip(); // the person sits at the bottom
	act(() => newGame(first === "random" ? Math.floor(Math.random() * 2) : Number(first)));
}

document.getElementById("newGame").addEventListener("click", askForNewGame);

// The choices in the dialog.
function getChosenComputer() {
	const opponent = newGameForm.opponent.value; // "person" or the depth of the computer
	if (opponent === "person")
		return null;
	return { player: Number(newGameForm.computer.value), depth: Number(opponent), pause: Number(newGameForm.speed.value) };
}

newGameForm.addEventListener("change", () => {
	document.getElementById("computerColor").hidden = getChosenComputer() === null;
	document.getElementById("computerSpeed").hidden = getChosenComputer() === null;
	for (let player = 0; player < 2; player++) {
		document.getElementById("firstName" + player).textContent = getName(player, getChosenComputer());
	}
});
newGameDialog.addEventListener("close", () => {
	if (newGameDialog.returnValue === "start") // after Esc it is empty and the current game continues
		startGame(getChosenComputer(), newGameForm.first.value);
});

async function start() {
	if (typeof createEngine === "undefined") {
		statusText.textContent = "engine.js is missing. README.md explains how to build it.";
		return;
	}
	await loadEngine();
	startGame(null, "0");
	askForNewGame();
}

start();
