#include "Position.h"

uint16_t Position::distanceToFinish(uint8_t player) const {
	uint16_t distance = 0;
	for (uint8_t point = 1; point <= HIT_INDEX; point++) {
		distance += point * checkers[player][point];
	}
	return distance;
}

Position startingPosition() {
	Position position;
	for (uint8_t player = 0; player < 2; player++) {
		position.checkers[player][24] = 2;
		position.checkers[player][13] = 5;
		position.checkers[player][8] = 3;
		position.checkers[player][6] = 5;
	}
	return position;
}
