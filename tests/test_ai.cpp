#include "ai.h"
#include "game.h"

#include <iostream>

// 不用 assert：Release/NDEBUG 下也会检查失败并返回非零。
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

int main() {
    GameState game = createGame();
    Enemy& enemy = game.enemies.front();
    enemy.memory = {true, {3, 4}, 2};
    enemy.perception = {true, {1, 1}, 7};
    enemy.path = {{7, 3}};
    const Enemy before = enemy;
    for (EnemyType type : {EnemyType::Hunter, EnemyType::Guardian,
                           EnemyType::Ambusher, EnemyType::Fleeing}) {
        enemy.type = type;
        Action action = makeDecision(enemy, game);
        CHECK(action.type == ActionType::Wait);
        CHECK(action.target == before.pos);
        CHECK(enemy.type == type && enemy.pos == before.pos && enemy.hp == before.hp);
        CHECK(enemy.home == before.home && enemy.path == before.path);
        CHECK(enemy.goal == before.goal && enemy.state == before.state);
        CHECK(enemy.memory.lastSeenTurn == before.memory.lastSeenTurn);
    }
    Perception perception = updatePerception(enemy, game);
    CHECK(!perception.seesPlayer && perception.distanceToPlayer == -1);
    updateMemory(enemy, 100);
    shareInformation(game.enemies, 100);
    CHECK(enemy.memory.hasLastSeen && enemy.memory.lastSeen == before.memory.lastSeen);
    CHECK(enemy.memory.lastSeenTurn == 2);
    CHECK(enemy.pos == before.pos && enemy.hp == before.hp && enemy.path == before.path);
    CHECK(game.player.pos == Point{1, 1} && game.player.hp == PLAYER_MAX_HP);
    CHECK(game.turn == 0 && game.result == GameResult::Running);
    std::vector<Enemy> empty;
    shareInformation(empty, 0);
    CHECK(empty.empty());
    std::cout << "PASS AI foundation contract (NOT perception/FSM acceptance).\n";
}
