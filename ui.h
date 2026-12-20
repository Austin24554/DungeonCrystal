#pragma once
#include "common.h"

void initUI();
void renderGame(const GameState& game);
Command readCommand();
Command showGameResult(GameResult result);
void closeUI();
