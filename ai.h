#pragma once
#include "common.h"

Perception updatePerception(const Enemy& enemy, const GameState& game);
void updateMemory(Enemy& enemy, int currentTurn);
Action makeDecision(Enemy& enemy, const GameState& game);
void shareInformation(std::vector<Enemy>& enemies, int currentTurn);
