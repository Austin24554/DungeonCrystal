#pragma once
#include "common.h"

GameState createGame();
GameState createRandomGame(unsigned seed);
void updateGame(GameState& game, Command command);
bool movePlayer(GameState& game, Point target);
bool moveEnemy(GameState& game, int enemyId, Point target);
// 自动攻击四方向相邻敌人中 HP 最低者；同 HP 时攻击 id 较小者。
void playerAttack(GameState& game);
void executeAction(GameState& game, int enemyId, const Action& action);
// 玩家进入道具所在格后自动拾取；每个道具最多拾取一次。
void collectItems(GameState& game);
GameResult checkGameResult(const GameState& game);
void addLog(GameState& game, const std::string& message);
