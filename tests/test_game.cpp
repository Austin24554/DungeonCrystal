#include "game.h"
#include "map.h"

#include <iostream>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

int main() {
    GameState game = createGame();
    CHECK(game.map.width == 30 && game.map.height == 20);
    CHECK(game.player.hp == 100 && game.player.attack == 25 && game.player.crystals == 0);
    CHECK(isWalkable(game.map, game.player.pos));
    CHECK(game.enemies.size() == 1 && game.items.size() == 3);
    const Enemy originalEnemy = game.enemies.front();
    CHECK(originalEnemy.id == 42 && originalEnemy.hp == 100 && originalEnemy.attack == 10);
    CHECK(isWalkable(game.map, originalEnemy.pos) && originalEnemy.pos != game.player.pos);
    for (std::size_t i = 0; i < game.items.size(); ++i) {
        CHECK(isWalkable(game.map, game.items[i].pos));
        CHECK(game.items[i].pos != game.player.pos && game.items[i].pos != originalEnemy.pos);
        CHECK(game.items[i].type == ItemType::Crystal && !game.items[i].collected);
        for (std::size_t j = i + 1; j < game.items.size(); ++j)
            CHECK(game.items[i].pos != game.items[j].pos);
    }
    CHECK(!movePlayer(game, {0, 1}) && !movePlayer(game, {-1, 1}));
    CHECK(!movePlayer(game, {2, 2}) && !movePlayer(game, {10, 1}));
    CHECK(!movePlayer(game, game.player.pos));
    CHECK(movePlayer(game, {2, 1}));
    CHECK(game.turn == 0); // helper 不推进回合，由 updateGame 统一负责。
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{1, 1} && game.turn == 1);
    updateGame(game, Command::Up);
    CHECK(game.player.pos == Point{1, 1} && game.turn == 2);
    updateGame(game, Command::Wait);
    CHECK(game.turn == 3 && game.enemies.front().pos == originalEnemy.pos);
    updateGame(game, Command::None);
    CHECK(game.turn == 3);
    CHECK(moveEnemy(game, 42, {7, 3}));
    CHECK(game.enemies.front().pos == Point{7, 3});
    CHECK(!moveEnemy(game, 0, {8, 3}) && !moveEnemy(game, 999, {8, 3}));
    CHECK(!moveEnemy(game, 42, {9, 3}) && !moveEnemy(game, 42, {8, 4}));
    game.player.pos = {8, 3};
    CHECK(!movePlayer(game, {7, 3}) && !moveEnemy(game, 42, {8, 3}));
    Enemy other;
    other.id = 99;
    other.pos = {7, 4};
    game.enemies.push_back(other);
    CHECK(!moveEnemy(game, 42, {7, 4}));
    game.enemies[1].hp = 0;
    CHECK(moveEnemy(game, 42, {7, 4}));
    game.enemies[0].hp = 0;
    CHECK(!moveEnemy(game, 42, {8, 4}));
    CHECK(movePlayer(game, {7, 3})); // 死亡敌人不阻挡。
    game.player.pos = {14, 3};
    CHECK(!movePlayer(game, {15, 3}));
    game.enemies[0].hp = 100;
    game.enemies[0].pos = {14, 4};
    CHECK(!moveEnemy(game, 42, {15, 4}));
    const auto logCount = game.logs.size();
    addLog(game, "test log");
    CHECK(game.logs.size() == logCount + 1 && game.logs.back() == "test log");
    updateGame(game, Command::Quit);
    CHECK(game.result == GameResult::Quit && game.turn == 3);
    updateGame(game, Command::Right);
    CHECK(game.player.pos == Point{14, 3} && game.turn == 3);
    CHECK(!movePlayer(game, {13, 3}) && !moveEnemy(game, 42, {13, 4}));
    CHECK(checkGameResult(game) == GameResult::Quit);
    std::cout << "PASS core movement/collision/turn contract (combat/items/victory pending).\n";
}
