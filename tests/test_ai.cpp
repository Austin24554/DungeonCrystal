#include "ai.h"
#include "game.h"
#include "map.h"

#include <iostream>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

namespace {
int checkPerceptionAndMemory() {
    GameState game = createGame();
    Enemy& enemy = game.enemies.front();
    game.player.pos = {5, 3};
    enemy.perception = updatePerception(enemy, game);
    CHECK(enemy.perception.seesPlayer);
    CHECK(enemy.perception.playerPos == Point{5, 3});
    CHECK(enemy.perception.distanceToPlayer == 1);
    updateMemory(enemy, 4);
    CHECK(enemy.memory.hasLastSeen && enemy.memory.lastSeenTurn == 4);

    game.player.pos = {6, 2};
    enemy.perception = updatePerception(enemy, game);
    updateMemory(enemy, 5);
    CHECK(enemy.memory.lastSeen == Point{6, 2} && enemy.memory.lastSeenTurn == 5);

    game.player.invisibleTurns = 1;
    enemy.perception = updatePerception(enemy, game);
    CHECK(!enemy.perception.seesPlayer && enemy.perception.distanceToPlayer == -1);
    updateMemory(enemy, 12);
    CHECK(enemy.memory.hasLastSeen && enemy.memory.lastSeenTurn == 5);
    updateMemory(enemy, 13);
    CHECK(!enemy.memory.hasLastSeen);

    game.player.invisibleTurns = 0;
    game.player.pos = {13, 3};
    CHECK(!updatePerception(enemy, game).seesPlayer); // 距离 7，超出默认范围。
    enemy.pos = {14, 3};
    game.player.pos = {16, 3};
    CHECK(!updatePerception(enemy, game).seesPlayer); // x=15 的墙带。
    return 0;
}

int checkDecisions() {
    GameState game = createGame();
    Enemy& enemy = game.enemies.front();
    enemy.path = {{7, 3}};
    game.turn = 10;
    game.player.pos = {10, 3};
    enemy.perception = {true, game.player.pos, 4};

    Action action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Chase && action.type == ActionType::Move);
    CHECK(action.target == Point{10, 3} && enemy.goal == action.target);

    updateMemory(enemy, game.turn);
    enemy.perception = {};
    game.player.pos = {1, 1};
    action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Search && action.type == ActionType::Move);
    CHECK(action.target == Point{10, 3});
    CHECK(enemy.pos == Point{6, 3} && enemy.hp == ENEMY_MAX_HP);
    CHECK(enemy.path == Path{{7, 3}});

    game.turn = 18;
    action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Patrol && action.type == ActionType::Wait);

    enemy.type = EnemyType::Guardian;
    enemy.pos = {8, 3};
    enemy.perception = {true, {12, 3}, 4};
    action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Patrol && action.type == ActionType::Move);
    CHECK(action.target == enemy.home);
    enemy.perception = {true, {10, 3}, 2}; // 守区边界内仍会追。
    CHECK(makeDecision(enemy, game).target == Point{10, 3});
    CHECK(enemy.state == EnemyState::Chase);

    enemy.type = EnemyType::Ambusher;
    enemy.perception = {true, {9, 3}, 1};
    action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Attack && action.type == ActionType::Attack);
    CHECK(action.target == Point{9, 3});

    enemy.type = EnemyType::Fleeing;
    enemy.perception = {};
    enemy.hp = 33;
    action = makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Heal && action.type == ActionType::Heal);
    CHECK(action.target == enemy.pos && enemy.hp == 33);
    executeAction(game, enemy.id, action);
    CHECK(enemy.hp == 63 && makeDecision(enemy, game).type == ActionType::Heal);
    enemy.hp = enemy.maxHp;
    CHECK(makeDecision(enemy, game).type == ActionType::Move);
    CHECK(enemy.state == EnemyState::Patrol && enemy.goal == enemy.home);
    return 0;
}

int checkSharedInformation() {
    std::vector<Enemy> enemies(4);
    enemies[0].pos = {1, 1};
    enemies[1].pos = {7, 1};
    enemies[2].pos = {8, 1};
    enemies[3].pos = {2, 1};
    enemies[3].hp = 0;
    enemies[0].memory = {true, {2, 2}, 5};
    enemies[1].memory = {true, {3, 2}, 3};
    enemies[3].memory = {true, {3, 3}, 6};

    shareInformation(enemies, 6);
    CHECK(enemies[0].memory.lastSeenTurn == 5); // 死敌人的情报被忽略。
    CHECK(enemies[1].memory.lastSeen == Point{2, 2});
    CHECK(enemies[1].memory.lastSeenTurn == 5);
    CHECK(enemies[2].memory.lastSeenTurn == 3); // 本轮只收到接力前的旧情报。
    CHECK(enemies[3].memory.lastSeenTurn == 6);

    shareInformation(enemies, 7);
    CHECK(enemies[2].memory.lastSeen == Point{2, 2});
    CHECK(enemies[2].memory.lastSeenTurn == 5);
    shareInformation(enemies, 13);
    CHECK(!enemies[0].memory.hasLastSeen && !enemies[1].memory.hasLastSeen &&
          !enemies[2].memory.hasLastSeen);
    return 0;
}

int checkPatrolAndSearch() {
    GameState game = createRandomGame(17);
    Enemy& enemy = game.enemies.front();
    const Point start = enemy.home;
    // 敌人只在偶数回合移动，完整往返需要 8 回合。
    for (int i = 0; i < 8; ++i) {
        updateGame(game, Command::Wait);
        CHECK(enemy.state == EnemyState::Patrol);
        if (i == 3) CHECK(enemy.pos == enemy.patrolEnd);
    }
    CHECK(enemy.pos == start);

    // 在空房中失去目标，向目击点附近搜索。移动隐藏玩家不影响搜索决策。
    game.map = generateMap(9, 9);
    enemy.pos = {4, 4};
    enemy.home = enemy.pos;
    enemy.memory = {true, enemy.pos, 4};
    enemy.perception = {};
    game.turn = 5;
    game.player.invisibleTurns = 5;
    game.player.pos = {4, 3};
    Action first = makeDecision(enemy, game);
    CHECK(first.type == ActionType::Move && enemy.state == EnemyState::Search);
    CHECK(getDistance(first.target, enemy.memory.lastSeen) == 1);
    game.player.pos = {3, 2};
    CHECK(makeDecision(enemy, game).target == first.target);
    game.turn += 2;
    CHECK(makeDecision(enemy, game).target != first.target);
    game.turn = 4 + MEMORY_DURATION;
    updateMemory(enemy, game.turn);
    makeDecision(enemy, game);
    CHECK(enemy.state == EnemyState::Patrol && !enemy.memory.hasLastSeen);
    return 0;
}

int checkFlank() {
    GameState game;
    game.map = generateMap(9, 9);
    // executeAction 只在偶数回合真正移动敌人。
    game.turn = 2;
    game.player.pos = {4, 4};
    game.enemies.resize(2);
    Enemy& hunter = game.enemies[0];
    Enemy& ambusher = game.enemies[1];
    hunter.id = 1;
    hunter.pos = {2, 4};
    hunter.perception = updatePerception(hunter, game);
    updateMemory(hunter, game.turn);
    ambusher.id = 2;
    ambusher.type = EnemyType::Ambusher;
    ambusher.pos = {4, 1};
    game.map.tiles[2][4] = Tile::Wall;
    ambusher.perception = updatePerception(ambusher, game);
    CHECK(!ambusher.perception.seesPlayer);
    shareInformation(game.enemies, game.turn);
    CHECK(makeDecision(hunter, game).target == game.player.pos);
    Action action = makeDecision(ambusher, game);
    CHECK(action.type == ActionType::Move && ambusher.state == EnemyState::Chase);
    CHECK(getDistance(action.target, game.player.pos) == 1 && action.target != Point{3, 4});
    executeAction(game, ambusher.id, action);
    CHECK(getDistance(ambusher.pos, Point{4, 1}) == 1);
    for (Point step : ambusher.path) CHECK(step != hunter.pos && step != game.player.pos);
    return 0;
}

int checkGameTurn() {
    GameState game = createGame();
    game.player.pos = {5, 3};
    updateGame(game, Command::Wait);
    CHECK(game.turn == 1 && game.player.hp == PLAYER_MAX_HP - ENEMY_ATTACK);
    CHECK(game.enemies.front().memory.lastSeenTurn == 1);
    CHECK(game.enemies.front().state == EnemyState::Attack);

    game.player.invisibleTurns = 1;
    updateGame(game, Command::Wait);
    CHECK(game.turn == 2 && game.player.hp == PLAYER_MAX_HP - ENEMY_ATTACK);
    CHECK(game.enemies.front().state == EnemyState::Search);
    CHECK(game.enemies.front().memory.lastSeenTurn == 1);
    return 0;
}
}

int main() {
    if (checkPerceptionAndMemory() != 0) return 1;
    if (checkDecisions() != 0) return 1;
    if (checkSharedInformation() != 0) return 1;
    if (checkPatrolAndSearch() != 0) return 1;
    if (checkFlank() != 0) return 1;
    if (checkGameTurn() != 0) return 1;
    std::cout << "PASS AI perception, memory, decisions, sharing and game turn.\n";
}
