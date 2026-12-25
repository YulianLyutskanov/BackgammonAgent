// Draws the evaluation after every turn as a line. Above the middle White is ahead, below it Black.

const CHART_WIDTH = 420;
const CHART_HEIGHT = 200;
const CHART_LEFT = 32; // the numbers of the scale are on the left of this
const CHART_RIGHT = 412;
const CHART_TOP = 8;
const CHART_BOTTOM = 176;
const CHART_MIDDLE = (CHART_TOP + CHART_BOTTOM) / 2;

const chart = document.getElementById("chart");
chart.setAttribute("viewBox", `0 0 ${CHART_WIDTH} ${CHART_HEIGHT}`);

// turns: see WebGame::getHistory. selected is the number of the marked turn, 0 is the start of the game.
function drawChart(turns, selected) {
	// A won game is worth 1000 and would flatten the rest, so the scale fits the other turns
	// and the last point stays at its edge. It is the same in both directions, so 0 is in the middle.
	const highest = Math.max(20, ...turns.slice(0, -1).map(turn => Math.abs(turn.value)));
	const limit = Math.ceil(highest / 20) * 20;
	const values = [0, ...turns.map(turn => Math.min(Math.max(turn.value, -limit), limit))]; // the start is equal
	const x = number => CHART_LEFT + (CHART_RIGHT - CHART_LEFT) * number / turns.length;
	const y = value => CHART_MIDDLE - (CHART_MIDDLE - CHART_TOP) * value / limit;

	chart.replaceChildren();
	for (const value of [limit, limit / 2, 0, -limit / 2, -limit]) {
		addTo(chart, "line", { class: value === 0 ? "axis" : "grid", x1: CHART_LEFT, x2: CHART_RIGHT, y1: y(value), y2: y(value) });
		addTo(chart, "text", { class: "scale", x: CHART_LEFT - 6, y: y(value) + 4 }, Math.abs(value));
	}
	const step = turns.length > 100 ? 20 : 10;
	for (let number = step; number <= turns.length; number += step) {
		addTo(chart, "text", { class: "turnNumber", x: x(number), y: CHART_BOTTOM + 18 }, number);
	}

	addTo(chart, "polyline", { class: "value", points: values.map((value, number) => `${x(number)},${y(value)}`).join(" ") });
	addTo(chart, "line", { class: "axis", x1: x(selected), x2: x(selected), y1: CHART_TOP, y2: CHART_BOTTOM });
	addTo(chart, "circle", { class: "marker", cx: x(selected), cy: y(values[selected]), r: 5 });
}

// The number of the turn that is closest to this place on the screen.
function findTurn(screenX, turnCount) {
	const box = chart.getBoundingClientRect();
	const chartX = (screenX - box.left) / box.width * CHART_WIDTH;
	const number = Math.round((chartX - CHART_LEFT) / (CHART_RIGHT - CHART_LEFT) * turnCount);
	return Math.min(Math.max(number, 0), turnCount);
}
