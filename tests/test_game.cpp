#include "game.h"
#include "map.h"

#include <iostream>

// 不用 assert：Release/NDEBUG 下也会检查失败并返回非零。
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

namespace {
Enemy makeEnemy(int id, Point pos) {
    Enemy enemy;
    enemy.id = id;
    enemy.pos = pos;
    enemy.home = pos;
    enemy.goal = pos;
    return enemy;
}

int checkInitialWorld(const GameState& game) {
    CHECK(game.map.width == 30 && game.map.height == 20);
    CHECK(game.player.hp == 100 && game.player.attack == 8 &&
          game.player.crystals == 0);
    CHECK(isWalkable(game.map, game.player.pos));
    CHECK(game.enemies.size() == 5 && game.items.size() == 10);
    int hunters = 0, guards = 0, ambushers = 0, fleeing = 0;
    for (std::size_t i = 0; i < game.enemies.size(); ++i) {
        const Enemy& enemy = game.enemies[i];
        CHECK(enemy.pos == enemy.home && enemy.pos == enemy.goal);
        CHECK(!findPath(game.map, game.player.pos, enemy.pos).empty());
        CHECK(game.map.tiles[enemy.pos.y][enemy.pos.x] == Tile::Floor);
        for (std::size_t j = 0; j < i; ++j) {
            CHECK(enemy.id != game.enemies[j].id && enemy.pos != game.enemies[j].pos);
        }
        hunters += enemy.type == EnemyType::Hunter;
        guards += enemy.type == EnemyType::Guardian;
        ambushers += enemy.type == EnemyType::Ambusher;
        fleeing += enemy.type == EnemyType::Fleeing;
    }
    CHECK(hunters == 1 && guards == 2 && ambushers == 1 && fleeing == 1);

    const Enemy originalEnemy = game.enemies.front();
    CHECK(originalEnemy.id == 42 && originalEnemy.hp == 100 &&
          originalEnemy.attack == 10);
    CHECK(isWalkable(game.map, originalEnemy.pos) &&
          originalEnemy.pos != game.player.pos);
    int crystals = 0, heals = 0, speeds = 0, invisible = 0;
    for (std::size_t i = 0; i < game.items.size(); ++i) {
        const Item& item = game.items[i];
        CHECK(!item.collected && !findPath(game.map, game.player.pos, item.pos).empty());
        CHECK(game.map.tiles[item.pos.y][item.pos.x] == Tile::Floor);
        for (const Enemy& enemy : game.enemies) CHECK(item.pos != enemy.pos);
        crystals += item.type == ItemType::Crystal;
        heals += item.type == ItemType::Heal;
        speeds += item.type == ItemType::Speed;
        invisible += item.type == ItemType::Invisibility;
        for (std::size_t j = i + 1; j < game.items.size(); ++j)
            CHECK(game.items[i].pos != game.items[j].pos);
    }
    CHECK(crystals == REQUIRED_CRYSTALS && heals == 3 && speeds == 2 && invisible == 2);
    return 0;
}

int checkRandomLevels() {
    CHECK(createRandomGame(5).map.tiles == createRandomGame(5).map.tiles);
    CHECK(createRandomGame(5).map.tiles != createRandomGame(6).map.tiles);
    for (unsigned seed = 0; seed < 1000; ++seed) {
        GameState game = createRandomGame(seed);
        CHECK(checkInitialWorld(game) == 0);
        CHECK(game.player.pos == Point{1, 1});
        CHECK(game.map.tiles[18][28] == Tile::Exit);
        for (int x = 0; x < MAP_WIDTH; ++x) {
            CHECK(game.map.tiles[0][x] == Tile::Wall);
            CHECK(game.map.tiles[MAP_HEIGHT - 1][x] == Tile::Wall);
        }
        for (const auto& row : game.map.tiles)
            CHECK(row.front() == Tile::Wall && row.back() == Tile::Wall);
        CHECK(!findPath(game.map, game.player.pos, {28, 18}).empty());
        for (const Enemy& enemy : game.enemies) {
            CHECK(getDistance(enemy.home, game.player.pos) > enemy.viewRange);
            CHECK(findPath(game.map, enemy.home, enemy.patrolEnd).size() == 2);
        }
    }
    return 0;
}

int checkMovementAndTurnContract() {
    GameState game = createGame();
    const Point enemyStart = game.enemies.front().pos;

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
    CHECK(game.turn == 3 && game.enemies.front().pos == enemyStart);
    updateGame(game, Command::None);
    CHECK(game.turn == 3);

    CHECK(moveEnemy(game, 42, {7, 3}));
    CHECK(game.enemies.front().pos == Point{7, 3});
    CHECK(!moveEnemy(game, 0, {8, 3}) && !moveEnemy(game, 999, {8, 3}));
    CHECK(!moveEnemy(game, 42, {9, 3}) && !moveEnemy(game, 42, {8, 4}));
    game.player.pos = {8, 3};
    CHECK(!movePlayer(game, {7, 3}) && !moveEnemy(game, 42, {8, 3}));

    game.enemies.push_back(makeEnemy(99, {7, 4}));
    CHECK(!moveEnemy(game, 42, {7, 4}));
    game.enemies.back().hp = 0;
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
    return 0;
}

int checkPlayerAttack() {
    GameState miss = createGame();
    updateGame(miss, Command::Attack);
    CHECK(miss.enemies.front().hp == 100);
    CHECK(miss.turn == 1);
    CHECK(miss.logs.back().find("no adjacent enemy") != std::string::npos);

    GameState damage = createGame();
    damage.player.pos = {5, 3};
    damage.enemies.front().pos = {6, 3};
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies.front().hp == 92);
    CHECK(damage.turn == 1);

    // 不喝药一直换血，玩家先倒下。
    for (int i = 1; i < 10; ++i) updateGame(damage, Command::Attack);
    CHECK(damage.result == GameResult::Lost && damage.enemies.front().hp == 20);

    // 每挨三下退一步捡药，让猎人跟上，三瓶药都不溢出。
    damage = createGame();
    damage.player.pos = {6, 3};
    damage.enemies = {makeEnemy(42, {7, 3})};
    damage.items = {{{5, 3}, ItemType::Heal}, {{4, 3}, ItemType::Heal},
                    {{3, 3}, ItemType::Heal}};
    for (int i = 1; i <= 13; ++i) {
        updateGame(damage, Command::Attack);
        if (i <= 9 && i % 3 == 0) updateGame(damage, Command::Left);
    }
    CHECK(damage.result == GameResult::Running && damage.player.hp == 70);
    CHECK(damage.enemies.front().hp == 0);
    CHECK(damage.logs.back().find("defeated") != std::string::npos);
    const auto logCount = damage.logs.size();
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies.front().hp == 0);
    CHECK(damage.logs.size() == logCount + 1);

    damage.enemies.push_back(makeEnemy(43, {4, 3}));
    for (int i = 0; i < 6; ++i) updateGame(damage, Command::Attack);
    CHECK(damage.player.hp == 10 && damage.enemies.back().hp == 52);
    updateGame(damage, Command::Attack);
    CHECK(damage.result == GameResult::Lost && damage.enemies.back().hp == 44);

    GameState choose = createGame();
    choose.player.pos = {5, 3};
    choose.enemies.front().pos = {6, 3};
    choose.enemies.push_back(makeEnemy(7, {5, 4}));
    choose.enemies.back().hp = 50;
    playerAttack(choose);
    CHECK(choose.enemies.front().hp == 100);
    CHECK(choose.enemies.back().hp == 42);
    return 0;
}

int checkEnemyActions() {
    GameState attack = createGame();
    attack.player.pos = {5, 3};
    attack.enemies.front().pos = {6, 3};
    executeAction(attack, 42, {ActionType::Attack, attack.player.pos});
    CHECK(attack.player.hp == 90);
    CHECK(attack.result == GameResult::Running);

    GameState farAway = createGame();
    executeAction(farAway, 42, {ActionType::Attack, farAway.player.pos});
    CHECK(farAway.player.hp == 100);
    CHECK(farAway.logs.back().find("invalid") != std::string::npos);

    GameState wrongTarget = createGame();
    wrongTarget.player.pos = {5, 3};
    wrongTarget.enemies.front().pos = {6, 3};
    executeAction(wrongTarget, 42, {ActionType::Attack, {0, 0}});
    CHECK(wrongTarget.player.hp == 100);

    GameState lethal = createGame();
    lethal.player.pos = {5, 3};
    lethal.player.hp = 5;
    lethal.enemies.front().pos = {6, 3};
    executeAction(lethal, 42, {ActionType::Attack, lethal.player.pos});
    CHECK(lethal.player.hp == 0);
    CHECK(lethal.result == GameResult::Lost);

    GameState heal = createGame();
    heal.enemies.front().hp = 40;
    executeAction(heal, 42, {ActionType::Heal, heal.enemies.front().pos});
    CHECK(heal.enemies.front().hp == 70);
    heal.enemies.front().hp = 90;
    executeAction(heal, 42, {ActionType::Heal, heal.enemies.front().pos});
    CHECK(heal.enemies.front().hp == 100);
    heal.enemies.front().hp = 20;
    executeAction(heal, 42, {ActionType::Heal, {0, 0}});
    CHECK(heal.enemies.front().hp == 20);
    return 0;
}

int checkItemsAndEffects() {
    GameState crystal = createGame();
    updateGame(crystal, Command::Right);
    updateGame(crystal, Command::Right);
    updateGame(crystal, Command::Right);
    CHECK(crystal.player.pos == Point{4, 1});
    CHECK(crystal.player.crystals == 1);
    CHECK(crystal.items[0].collected);
    CHECK(crystal.items[1].collected == false);
    CHECK(crystal.items[2].collected == false);

    GameState heal = createGame();
    heal.player.hp = 50;
    heal.items.push_back({{1, 1}, ItemType::Heal, false});
    collectItems(heal);
    CHECK(heal.player.hp == 80);
    CHECK(heal.items.back().collected);
    collectItems(heal);
    CHECK(heal.player.hp == 80);

    heal.player.hp = 90;
    heal.items.push_back({{1, 1}, ItemType::Heal, false});
    collectItems(heal);
    CHECK(heal.player.hp == 100);

    GameState speed = createGame();
    speed.items.push_back({{1, 1}, ItemType::Speed, false});
    collectItems(speed);
    CHECK(speed.player.speedTurns == 5);
    updateGame(speed, Command::Wait);
    CHECK(speed.player.speedTurns == 4);

    GameState invisible = createGame();
    invisible.items.push_back({{1, 1}, ItemType::Invisibility, false});
    collectItems(invisible);
    CHECK(invisible.player.invisibleTurns == 5);
    updateGame(invisible, Command::Wait);
    CHECK(invisible.player.invisibleTurns == 4);
    return 0;
}

int checkSpeedMovement() {
    GameState game = createGame();
    game.enemies.clear();
    game.player.pos = {12, 13};
    updateGame(game, Command::Right);
    CHECK(game.player.pos == Point{13, 13} && game.player.speedTurns == 5);
    updateGame(game, Command::Right);
    CHECK(game.player.pos == Point{15, 13} && game.turn == 2);
    CHECK(game.player.speedTurns == 4);
    game.player.pos = {3, 1};
    updateGame(game, Command::Right);
    CHECK(game.player.pos == Point{4, 1} && game.player.crystals == 1);
    game.player.pos = {7, 1};
    updateGame(game, Command::Right);
    CHECK(game.player.pos == Point{8, 1}); // 第二格是墙。
    game.enemies.push_back(makeEnemy(9, {6, 1}));
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{7, 1} && game.player.hp == 90);
    game.enemies.clear();
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{5, 1} && game.player.speedTurns == 0);
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{4, 1} && game.player.crystals == 1);
    return 0;
}

// 用实际按键验证两条固定路线。全程不攻击，只靠走位、等待和自动拾取。
int checkLevelRoutes() {
    GameState game;
    auto play = [&](const std::string& keys) {
        for (char key : keys) {
            switch (key) {
            case 'w': updateGame(game, Command::Up); break;
            case 's': updateGame(game, Command::Down); break;
            case 'a': updateGame(game, Command::Left); break;
            case 'd': updateGame(game, Command::Right); break;
            case ' ': updateGame(game, Command::Wait); break;
            }
        }
    };
    for (bool north : {true, false}) {
        game = createGame();
        play("dddssaasssddss");
        CHECK(game.player.invisibleTurns == 4);
        play("ddddwwddss");
        CHECK(game.player.crystals == 2);
        play("ssssdsdd");
        CHECK(game.player.speedTurns == 5);
        if (north) {
            play("www  swwwdddd");
            CHECK(game.player.pos == Point{17, 5});
            play("wwddsdddsssddsssssssss");
        } else {
            play("ddd");
            CHECK(game.player.pos == Point{19, 13});
            play("wdwddsdddssss");
        }
        play("aassdddds");
        CHECK(game.result == GameResult::Won && game.player.hp > 0);
    }
    game = createRandomGame(3);
    play("dddss dd sassssssdawwwwwdddddwddddwddsddddsddsdss asassaaaasaassdsddddddsdsddss");
    CHECK(game.result == GameResult::Won && game.player.hp > 0);
    for (const Enemy& enemy : game.enemies) CHECK(enemy.hp == enemy.maxHp);
    return 0;
}

int checkGameResults() {
    GameState running = createGame();
    CHECK(checkGameResult(running) == GameResult::Running);

    running.player.hp = 0;
    CHECK(checkGameResult(running) == GameResult::Lost);

    GameState win = createGame();
    win.player.crystals = REQUIRED_CRYSTALS;
    win.player.pos = {28, 18};
    CHECK(win.map.tiles[18][28] == Tile::Exit);
    CHECK(checkGameResult(win) == GameResult::Won);

    win.player.crystals = REQUIRED_CRYSTALS - 1;
    CHECK(checkGameResult(win) == GameResult::Running);

    win.player.crystals = REQUIRED_CRYSTALS;
    win.player.hp = 0;
    CHECK(checkGameResult(win) == GameResult::Lost); // 失败优先于胜利。

    GameState finished = win;
    finished.result = GameResult::Won;
    const int turnBefore = finished.turn;
    updateGame(finished, Command::Wait);
    CHECK(finished.turn == turnBefore);

    GameState alreadyDead = createGame();
    alreadyDead.player.hp = 0;
    updateGame(alreadyDead, Command::None);
    CHECK(alreadyDead.result == GameResult::Lost);
    CHECK(alreadyDead.turn == 0);
    return 0;
}
}

int main() {
    if (checkInitialWorld(createGame()) != 0) return 1;
    if (checkRandomLevels() != 0) return 1;
    if (checkMovementAndTurnContract() != 0) return 1;
    if (checkPlayerAttack() != 0) return 1;
    if (checkEnemyActions() != 0) return 1;
    if (checkItemsAndEffects() != 0) return 1;
    if (checkSpeedMovement() != 0) return 1;
    if (checkLevelRoutes() != 0) return 1;
    if (checkGameResults() != 0) return 1;
    std::cout << "PASS core movement, combat, items, turn order and victory rules.\n";
}
