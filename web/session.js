// Counts how many games the person and the computer have won. Every opponent has its own score, so depth 2 and depth 3
// are not mixed. The scores are kept in the browser, also after the page is closed, until "Restart" is pressed.

const SCORES_NAME = "sessionScores";

const sessionPanel = document.getElementById("session");

let countedGame = 0; // the number of the last game that is in the score

function loadScores() {
	return JSON.parse(localStorage.getItem(SCORES_NAME) ?? "{}");
}

function getScore() {
	return loadScores()[getComputerName(computer)] ?? { person: 0, computer: 0 };
}

function saveScore(score) {
	localStorage.setItem(SCORES_NAME, JSON.stringify({ ...loadScores(), [getComputerName(computer)]: score }));
}

// A finished game is drawn many times, for example after "Flip board", but it is counted only once.
function countWin(winner) {
	if (computer === null || countedGame === gameNumber)
		return;
	countedGame = gameNumber;
	const score = getScore();
	score[winner === computer.player ? "computer" : "person"]++;
	saveScore(score);
}

// Used by draw(). Two people have no score.
function drawSession() {
	sessionPanel.hidden = computer === null;
	if (computer === null)
		return;
	const score = getScore();
	document.getElementById("personWins").textContent = score.person;
	document.getElementById("computerWins").textContent = score.computer;
	document.getElementById("sessionOpponent").textContent = COMPUTER_NAMES[computer.name].split(" ")[0]; // "Beta", so it fits in one line
}

document.getElementById("restartSession").addEventListener("click", () => {
	saveScore({ person: 0, computer: 0 });
	drawSession();
});
