// Connects the buttons and the clicks on the board with the game.

const NAMES = ["White", "Black"];
const statusText = document.getElementById("status");
const undoButton = document.getElementById("undo");
const rollButton = document.getElementById("roll");
const endTurnButton = document.getElementById("endTurn");
const firstPlayerDialog = document.getElementById("firstPlayer");

let selected = null; // the point of the chosen checker

function describe(state) {
	if (state.winner !== null)
		return `${NAMES[state.winner]} wins${state.isGammon ? " with a gammon" : ""}!`;
	const name = NAMES[state.currentPlayer];
	if (state.dice.length === 0)
		return `${name}: roll the dice`;
	if (state.moves.length > 0)
		return selected === null ? `${name}: choose a checker` : `${name}: choose where to move`;
	return state.canUndo ? `${name}: end the turn` : `${name}: no legal moves`;
}

function draw() {
	const state = getState();
	const isOver = state.winner !== null;
	const isRolled = state.dice.length > 0;
	drawBoard(state, selected);
	statusText.textContent = describe(state);
	for (let player = 0; player < 2; player++) {
		document.getElementById("player" + player).classList.toggle("current", !isOver && player === state.currentPlayer);
	}
	undoButton.disabled = !state.canUndo;
	rollButton.hidden = isRolled;
	rollButton.disabled = isOver;
	endTurnButton.hidden = !isRolled;
	endTurnButton.disabled = !state.canEndTurn;
}

// Every action ends the same way: nothing is selected and the board is drawn again.
function act(action) {
	action();
	selected = null;
	draw();
}

function clickPoint(point) {
	const moves = getState().moves;
	if (moves.some(([from, to]) => from === selected && to === point)) {
		act(() => move(selected, point));
		return;
	}
	const canMove = moves.some(([from]) => from === point);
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
	if (event.code !== "Space" || firstPlayerDialog.open)
		return;
	event.preventDefault(); // otherwise Space would press the last clicked button, for example Undo
	if (!event.repeat)
		(rollButton.hidden ? endTurnButton : rollButton).click();
});

document.getElementById("flip").addEventListener("click", () => {
	flipBoard();
	const turn = document.getElementById("turn");
	turn.before(document.getElementById("player" + (1 - bottomPlayer)));
	turn.after(document.getElementById("player" + bottomPlayer));
	draw();
});
document.getElementById("newGame").addEventListener("click", () => {
	firstPlayerDialog.returnValue = "";
	firstPlayerDialog.showModal();
});
firstPlayerDialog.addEventListener("close", () => {
	const choice = firstPlayerDialog.returnValue;
	if (choice === "")
		return; // closed with Esc, the current game continues
	act(() => newGame(choice === "random" ? Math.floor(Math.random() * 2) : Number(choice)));
});

async function start() {
	if (typeof createEngine === "undefined") {
		statusText.textContent = "engine.js is missing. README.md explains how to build it.";
		return;
	}
	await loadEngine();
	act(() => newGame(0));
	firstPlayerDialog.showModal();
}

start();
