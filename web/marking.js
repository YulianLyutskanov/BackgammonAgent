// The person can mark the last turn of the computer as suspicious and show what they would play in its place.
// They do it in a copy of the game, so the real one is not touched. The marked turns are kept in the browser,
// also after the page is closed, until "Clear" is pressed, and can be downloaded as a file.

const STORAGE_NAME = "markedTurns";

const markButton = document.getElementById("mark");
const markingPanel = document.getElementById("marking");
const reasonInput = document.getElementById("reason");
const saveButton = document.getElementById("saveMark");
const cancelButton = document.getElementById("cancelMark");
const marksPanel = document.getElementById("marks");

let markedTurn = null; // the suspicious turn while the person shows a better one, otherwise null

function isMarking() {
	return markedTurn !== null;
}

function loadMarks() {
	return JSON.parse(localStorage.getItem(STORAGE_NAME) ?? "[]");
}

// When the person is to play, the last finished turn is the computer's. It must have moved something.
function canMark(state) {
	const turns = getHistory();
	return state.winner === null && !isComputerTurn(state) && turns.length > 0 && turns.at(-1).moves.length > 0;
}

// A turn that wins has already ended by itself.
function isMarkReady(state) {
	return state.canEndTurn || state.winner !== null;
}

// Used by draw().
function drawMarking(state) {
	const count = loadMarks().length;
	markButton.hidden = computer === null || isMarking();
	markButton.disabled = !canMark(state);
	markingPanel.hidden = !isMarking();
	saveButton.disabled = !isMarkReady(state);
	marksPanel.hidden = count === 0 || isMarking();
	document.getElementById("markCount").textContent = `Marked: ${count}`;
}

function startMarking() {
	markedTurn = getHistory().at(-1);
	reasonInput.value = "";
	startCopy();
}

function stopMarking() {
	markedTurn = null;
	returnToGame();
}

function saveMark() {
	endTurn(); // of the copy
	const mark = { time: new Date().toISOString(), computer: computer.name, depth: computer.depth, reason: reasonInput.value.trim(), computerTurn: markedTurn, myTurn: getHistory()[0] };
	localStorage.setItem(STORAGE_NAME, JSON.stringify([...loadMarks(), mark]));
	stopMarking();
}

// Always the whole list, so a newer file replaces the older one.
function downloadMarks() {
	const file = new Blob([JSON.stringify(loadMarks(), null, "\t")], { type: "application/json" });
	const link = document.createElement("a");
	link.href = URL.createObjectURL(file);
	link.download = "marked_moves.json";
	link.click();
	URL.revokeObjectURL(link.href);
}

// Asks first, because the deleted turns cannot come back.
function clearMarks() {
	if (!confirm("Delete all marked moves? Download them first if you need them."))
		return;
	localStorage.removeItem(STORAGE_NAME);
	drawMarking(getState());
}

markButton.addEventListener("click", () => act(startMarking));
saveButton.addEventListener("click", () => act(saveMark));
cancelButton.addEventListener("click", () => act(stopMarking));
document.getElementById("downloadMarks").addEventListener("click", downloadMarks);
document.getElementById("clearMarks").addEventListener("click", clearMarks);
