// Connects the buttons and the clicks on the board with the game.

const COLORS = ["White", "Black"];
const COMPUTER_NAMES = { random: "Random player", alpha: "Alpha Yuli", beta: "Beta Yuli" };
const DOUBLE_CLICK_TIME = 500; // the most milliseconds between its two clicks

const statusText = document.getElementById("status");
const undoButton = document.getElementById("undo");
const rollButton = document.getElementById("roll");
const endTurnButton = document.getElementById("endTurn");
const newGameDialog = document.getElementById("newGameDialog");
const newGameForm = newGameDialog.querySelector("form");

let computer = null; // { player, name, depth, pause }: its side, which one it is, how far it looks and the milliseconds between its steps; null for two people
let selected = null; // the point of the chosen checker
let lastClick = null; // { point, time }, or null after an action: the next click cannot be the second of a double click
let gameNumber = 0;  // tells a computer turn that its game was replaced by a new one

function getName(player, computer) {
	if (computer === null)
		return COLORS[player];
	return `${COLORS[player]} (${player === computer.player ? getComputerName(computer) : "you"})`;
}

function getComputerName({ name, depth }) {
	return name === "random" ? COMPUTER_NAMES[name] : `${COMPUTER_NAMES[name]}, depth ${depth}`;
}

function isComputerTurn(state) {
	return computer !== null && !isMarking() && state.currentPlayer === computer.player && state.winner === null;
}

function describe(state) {
	if (isMarking())
		return isMarkReady(state) ? "Save your move" : "What would you play instead?";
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
	const isOver = state.winner !== null && !isMarking();
	const isRolled = state.dice.length > 0;
	const isLocked = isOver || isComputerTurn(state);
	page.classList.toggle("review", isOver); // shows the evaluation in place of the buttons for playing
	if (isOver) {
		countWin(state.winner);
		drawReview();
	} else {
		drawBoard(state, selected);
	}
	statusText.textContent = describe(state);
	for (let player = 0; player < 2; player++) {
		document.getElementById("player" + player).classList.toggle("current", !isOver && player === state.currentPlayer);
		document.getElementById("name" + player).textContent = getName(player, computer);
	}
	undoButton.disabled = isLocked || !state.canUndo;
	rollButton.hidden = isRolled || isMarking();
	rollButton.disabled = isLocked;
	endTurnButton.hidden = !isRolled || isMarking();
	endTurnButton.disabled = isLocked || isMarking() || !state.canEndTurn;
	drawMarking(state);
	drawSession();
}

// Every action ends the same way: nothing is selected or clicked, the board is drawn, and the computer plays if it is its turn.
function act(action) {
	action();
	selected = null;
	lastClick = null;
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

	for (const [from, to] of chooseComputerTurn(computer.name, computer.depth)) {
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

// The first click chooses a checker and the second one its new place. A double click takes the checker off, if that is allowed.
function clickPoint(point, time) {
	const state = getState();
	if (isComputerTurn(state))
		return;
	const canPlay = (from, to) => state.moves.some(move => move[0] === from && move[1] === to);
	const isDoubleClick = lastClick !== null && lastClick.point === point && time - lastClick.time < DOUBLE_CLICK_TIME;
	if (isDoubleClick && canPlay(point, 0)) {
		act(() => move(point, 0));
		return;
	}
	if (canPlay(selected, point)) {
		act(() => move(selected, point));
		return;
	}
	lastClick = { point, time };
	const canMove = state.moves.some(([from]) => from === point);
	selected = canMove && point !== selected ? point : null;
	draw();
}

svg.addEventListener("click", event => {
	if (event.target.dataset.point !== undefined)
		clickPoint(Number(event.target.dataset.point), event.timeStamp);
});
undoButton.addEventListener("click", () => act(undo));
rollButton.addEventListener("click", () => act(roll));
endTurnButton.addEventListener("click", () => act(endTurn));

// Space presses whichever of "Roll dice" and "End turn" is shown. If it is disabled, nothing happens.
document.addEventListener("keydown", event => {
	if (event.code !== "Space" || event.target === reasonInput || document.querySelector("dialog[open]"))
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
	if (isMarking())
		stopMarking();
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
	const [name, depth] = newGameForm.opponent.value.split(" "); // for example "beta 2"
	if (name === "person")
		return null;
	return { player: Number(newGameForm.computer.value), name, depth: Number(depth), pause: Number(newGameForm.speed.value) };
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
