#pragma once
#include "Player.h"

// A player that lives in another program, for example Open Sage in Python. We write one line with the dice, the board
// and all legal boards after the turn. The answer is the number of one of them, so it can never break our rules.
class OutsidePlayer : public Player {
public:
	Turn chooseTurn(const Game& game) override;
};
