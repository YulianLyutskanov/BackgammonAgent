#pragma once
#include "../players/Player.h"

// Plays many games between two players and returns the share won by the first one, from 0 to 1.
// The games come in pairs with the same dice: in the second one the players change sides, so nobody gets better dice.
// The first pair uses the dice from firstSeed, the next one from firstSeed + 1 and so on.
// Several threads use the same two players at once, so a player must not change while it plays:
// ExpectiminimaxPlayer does not, but RandomPlayer does.
double winRate(Player& player, Player& opponent, int gameCount, unsigned firstSeed);
