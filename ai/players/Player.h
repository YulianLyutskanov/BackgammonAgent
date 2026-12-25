#pragma once
#include "../../core/Game.h"

// Anyone who can choose a turn by themselves. A person is not a Player: the page cannot stop and wait
// for a click inside a function, so people play through WebGame.
class Player {
public:
	virtual ~Player() = default;

	// The dice are already rolled. Returns one of game.getLegalTurns().
	virtual Turn chooseTurn(const Game& game) = 0;
};
