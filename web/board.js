// Draws the board as SVG. It knows where things are on the screen, but no rules.
// The board is seen from the side of bottomPlayer: their home is at the bottom right.

const MARGIN = 16;
const POINT_WIDTH = 50;
const POINT_HEIGHT = 215;
const BAR_WIDTH = 54;
const TRAY_WIDTH = 58;   // for the finished checkers
const HEIGHT = 520;      // of the playing field
const RADIUS = 22;
const MAX_VISIBLE = 5;   // taller stacks show a number instead
const FINISHED = 0;
const HIT = 25;

const BAR_X = MARGIN + 6 * POINT_WIDTH;
const RIGHT_X = BAR_X + BAR_WIDTH;
const TRAY_X = RIGHT_X + 6 * POINT_WIDTH + 12;
const TOTAL_WIDTH = TRAY_X + TRAY_WIDTH + 12;
const TOP = MARGIN;
const BOTTOM = MARGIN + HEIGHT;
const MIDDLE = MARGIN + HEIGHT / 2;

let bottomPlayer = 0;

function flipBoard() {
	bottomPlayer = 1 - bottomPlayer;
}

const svg = document.getElementById("board");
svg.setAttribute("viewBox", `0 0 ${TOTAL_WIDTH} ${HEIGHT + 2 * MARGIN}`);

function addTo(parent, tag, attributes, text) {
	const element = document.createElementNS("http://www.w3.org/2000/svg", tag);
	for (const name in attributes) {
		element.setAttribute(name, attributes[name]);
	}
	if (text !== undefined)
		element.textContent = text;
	parent.appendChild(element);
	return element;
}

function add(tag, attributes, text) {
	addTo(svg, tag, attributes, text);
}

// Places on the screen are numbered like the points of the bottom player: 12-1 are at the bottom, 13-24 at the top.
function toPlace(player, point) {
	return player === bottomPlayer ? point : 25 - point;
}

function placeX(place) {
	const column = place <= 12 ? 12 - place : place - 13;
	const start = column < 6 ? MARGIN : MARGIN + BAR_WIDTH;
	return start + column * POINT_WIDTH + POINT_WIDTH / 2;
}

function isTop(place) {
	return place >= 13;
}

function drawFrame() {
	add("rect", { class: "frame", x: 0, y: 0, width: TOTAL_WIDTH, height: HEIGHT + 2 * MARGIN, rx: 14 });
	add("rect", { class: "felt", x: MARGIN, y: TOP, width: 6 * POINT_WIDTH, height: HEIGHT });
	add("rect", { class: "felt", x: RIGHT_X, y: TOP, width: 6 * POINT_WIDTH, height: HEIGHT });
}

function drawPoints(player, targets) {
	for (let point = 1; point <= 24; point++) {
		const place = toPlace(player, point);
		const x = placeX(place);
		const base = isTop(place) ? TOP : BOTTOM;
		const tip = isTop(place) ? TOP + POINT_HEIGHT : BOTTOM - POINT_HEIGHT;
		const half = POINT_WIDTH / 2 - 1;
		const color = targets.includes(point) ? "target" : (point + player) % 2 ? "odd" : "even";
		add("polygon", { class: "point " + color, points: `${x - half},${base} ${x + half},${base} ${x},${tip}` });
	}
}

// The middle of a checker in a stack that grows from startY. Taller stacks do not grow on the screen.
function checkerY(startY, direction, index) {
	return startY + direction * (RADIUS + 1 + Math.min(index, MAX_VISIBLE - 1) * 2 * RADIUS);
}

// Draws a stack that grows from startY; direction is 1 for down and -1 for up.
// If the stack is selected, its last checker is highlighted.
function drawStack(player, count, x, startY, direction, isSelected) {
	const visible = Math.min(count, MAX_VISIBLE);
	for (let i = 0; i < visible; i++) {
		const y = checkerY(startY, direction, i);
		const isLast = i === visible - 1;
		add("circle", { class: `checker player${player} ${isLast && isSelected ? "selected" : ""}`, cx: x, cy: y, r: RADIUS });
		add("circle", { class: `ring player${player}`, cx: x, cy: y, r: RADIUS - 7 });
		if (isLast && count > MAX_VISIBLE)
			add("text", { class: `count player${player}`, x: x, y: y + 6 }, count);
	}
}

function drawCheckers(state, selected) {
	for (let player = 0; player < 2; player++) {
		const checkers = state.checkers[player];
		const isSelected = point => player === state.currentPlayer && point === selected;
		for (let point = 1; point <= 24; point++) {
			const place = toPlace(player, point);
			const top = isTop(place);
			drawStack(player, checkers[point], placeX(place), top ? TOP : BOTTOM, top ? 1 : -1, isSelected(point));
		}
		// Hit checkers wait on the half where they will enter.
		const direction = player === bottomPlayer ? -1 : 1;
		drawStack(player, checkers[HIT], BAR_X + BAR_WIDTH / 2, MIDDLE + direction * 6, direction, isSelected(HIT));
	}
}

// Finished checkers lie on their side next to the player's home.
function drawTray(player, count, isTarget) {
	const step = 16;
	const y = player === bottomPlayer ? MIDDLE + 12 : TOP;
	add("rect", { class: isTarget ? "tray target" : "tray", x: TRAY_X, y: y, width: TRAY_WIDTH, height: HEIGHT / 2 - 12, rx: 4 });
	for (let i = 0; i < count; i++) {
		const checkerY = player === bottomPlayer ? BOTTOM - 4 - (i + 1) * step : TOP + 4 + i * step;
		add("rect", { class: `checker player${player}`, x: TRAY_X + 5, y: checkerY + 1, width: TRAY_WIDTH - 10, height: step - 2, rx: 4 });
	}
}

// Where the checker number index of this point is on the screen, 0 is the first.
function findChecker(player, point, index) {
	const isBottom = player === bottomPlayer;
	if (point === HIT)
		return { x: BAR_X + BAR_WIDTH / 2, y: checkerY(MIDDLE + (isBottom ? -6 : 6), isBottom ? -1 : 1, index) };
	if (point === FINISHED)
		return { x: TRAY_X + TRAY_WIDTH / 2, y: isBottom ? BOTTOM - 12 - index * 16 : TOP + 12 + index * 16 };
	const place = toPlace(player, point);
	return { x: placeX(place), y: checkerY(isTop(place) ? TOP : BOTTOM, isTop(place) ? 1 : -1, index) };
}

// Arrows for the moves of a finished turn, from the place that a checker left to its new place.
function drawMoves(turn) {
	const marker = addTo(svg, "marker", { id: "arrowHead", viewBox: "0 0 10 10", refX: 6, refY: 5, markerWidth: 4, markerHeight: 4, orient: "auto" });
	addTo(marker, "path", { class: "arrowHead", d: "M0,0 L10,5 L0,10 z" });

	const count = [...turn.before[turn.player]]; // changes with every move
	for (const [from, to] of turn.moves) {
		count[from]--;
		const start = findChecker(turn.player, from, count[from]);
		const end = findChecker(turn.player, to, count[to]);
		count[to]++;
		add("line", { class: "arrow", x1: start.x, y1: start.y, x2: end.x, y2: end.y, "marker-end": "url(#arrowHead)" });
	}
}

const DOTS = {
	1: [[0, 0]],
	2: [[-1, -1], [1, 1]],
	3: [[-1, -1], [0, 0], [1, 1]],
	4: [[-1, -1], [1, -1], [-1, 1], [1, 1]],
	5: [[-1, -1], [1, -1], [0, 0], [-1, 1], [1, 1]],
	6: [[-1, -1], [1, -1], [-1, 0], [1, 0], [-1, 1], [1, 1]]
};

// The dice that are already played are faded.
function drawDice(state) {
	const size = 40;
	const gap = 10;
	const left = [...state.diceLeft];
	let x = RIGHT_X + 3 * POINT_WIDTH - (state.dice.length * (size + gap) - gap) / 2;
	for (const die of state.dice) {
		const index = left.indexOf(die);
		if (index >= 0)
			left.splice(index, 1);
		const look = `player${state.currentPlayer} ${index >= 0 ? "" : "used"}`;
		add("rect", { class: "die " + look, x: x, y: MIDDLE - size / 2, width: size, height: size, rx: 8 });
		for (const [column, row] of DOTS[die]) {
			add("circle", { class: "dot " + look, cx: x + size / 2 + column * 11, cy: MIDDLE + row * 11, r: 4 });
		}
		x += size + gap;
	}
}

// Invisible rectangles over everything. They make the whole point clickable, not only the checker.
function drawClickAreas(player) {
	for (let point = 1; point <= 24; point++) {
		const place = toPlace(player, point);
		add("rect", { class: "area", "data-point": point, x: placeX(place) - POINT_WIDTH / 2, y: isTop(place) ? TOP : MIDDLE + 25, width: POINT_WIDTH, height: HEIGHT / 2 - 25 });
	}
	add("rect", { class: "area", "data-point": HIT, x: BAR_X, y: TOP, width: BAR_WIDTH, height: HEIGHT });
	add("rect", { class: "area", "data-point": FINISHED, x: TRAY_X, y: player === bottomPlayer ? MIDDLE + 12 : TOP, width: TRAY_WIDTH, height: HEIGHT / 2 - 12 });
}

// selected is the point of the chosen checker, or null.
function drawBoard(state, selected) {
	const player = state.currentPlayer;
	const targets = state.moves.filter(([from]) => from === selected).map(([, to]) => to);

	svg.replaceChildren();
	drawFrame();
	drawPoints(player, targets);
	drawTray(0, state.checkers[0][FINISHED], player === 0 && targets.includes(FINISHED));
	drawTray(1, state.checkers[1][FINISHED], player === 1 && targets.includes(FINISHED));
	drawCheckers(state, selected);
	drawDice(state);
	drawClickAreas(player);
}
