// After the game every turn can be seen again: the board with its dice and moves, and beside it the evaluation.

const page = document.querySelector("main"); // has the class "review" while the game is over
const previousButton = document.getElementById("previousTurn");
const nextButton = document.getElementById("nextTurn");

let reviewedTurn = 0; // the turn on the screen, 0 is the start of the game

function describeTurn(turns) {
	if (reviewedTurn === 0)
		return "Start of the game";
	const turn = turns[reviewedTurn - 1];
	const text = `Turn ${reviewedTurn} of ${turns.length}: ${COLORS[turn.player]} rolled ${turn.dice[0]}-${turn.dice[1]}`;
	if (reviewedTurn === turns.length)
		return `${text} and wins`;
	const skipped = turn.moves.length === 0 ? " and cannot move" : "";
	const leader = turn.value === 0 ? "Nobody is ahead" : `${COLORS[turn.value > 0 ? 0 : 1]} is ahead by ${Math.abs(turn.value)}`;
	return `${text}${skipped}. ${leader}.`;
}

function drawTurn(turns) {
	if (reviewedTurn === 0) {
		drawBoard({ checkers: turns[0].before, currentPlayer: turns[0].player, dice: [], diceLeft: [], moves: [] }, null);
		return;
	}
	const turn = turns[reviewedTurn - 1];
	drawBoard({ checkers: turn.after, currentPlayer: turn.player, dice: turn.dice, diceLeft: turn.dice, moves: [] }, null);
	drawMoves(turn);
}

// Shows the chosen turn. Used by draw() after the end of the game.
function drawReview() {
	const turns = getHistory();
	reviewedTurn = Math.min(Math.max(reviewedTurn, 0), turns.length);
	drawTurn(turns);
	drawChart(turns, reviewedTurn);
	document.getElementById("resultTitle").textContent = describe(getState());
	document.getElementById("turnText").textContent = describeTurn(turns);
	for (let player = 0; player < 2; player++) {
		const dice = turns.filter(turn => turn.player === player).flatMap(turn => turn.dice);
		document.getElementById("resultName" + player).textContent = getName(player, computer);
		document.getElementById("diceTotal" + player).textContent = dice.reduce((sum, die) => sum + die, 0);
	}
	previousButton.disabled = reviewedTurn === 0;
	nextButton.disabled = reviewedTurn === turns.length;
}

function showTurn(number) {
	reviewedTurn = number;
	draw();
}

previousButton.addEventListener("click", () => showTurn(reviewedTurn - 1));
nextButton.addEventListener("click", () => showTurn(reviewedTurn + 1));

document.addEventListener("keydown", event => {
	if (!page.classList.contains("review") || document.querySelector("dialog[open]"))
		return;
	if (event.code === "ArrowLeft")
		showTurn(reviewedTurn - 1);
	if (event.code === "ArrowRight")
		showTurn(reviewedTurn + 1);
});

// A click on the chart shows this turn. Dragging goes through the turns.
chart.addEventListener("pointerdown", event => showTurn(findTurn(event.clientX, getHistory().length)));
chart.addEventListener("pointermove", event => {
	if (event.buttons > 0)
		showTurn(findTurn(event.clientX, getHistory().length));
});
