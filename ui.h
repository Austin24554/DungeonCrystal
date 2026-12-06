#pragma once
#include "common.h"

void initUI();
void renderGame(const GameState& game);
Command readCommand();
void showGameResult(GameResult result);
void closeUI();
