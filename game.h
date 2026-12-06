#pragma once
#include "common.h"

GameState createGame();
void updateGame(GameState& game, Command command);
bool movePlayer(GameState& game, Point target);
bool moveEnemy(GameState& game, int enemyId, Point target);
void playerAttack(GameState& game);
void executeAction(GameState& game, int enemyId, const Action& action);
void collectItems(GameState& game);
GameResult checkGameResult(const GameState& game);
void addLog(GameState& game, const std::string& message);
