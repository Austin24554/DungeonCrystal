#include "game.h"
#include "map.h"

#include <stdio.h>
#include <string.h>

/*
 * 测试仍然使用宏和普通函数。
 * 条件不成立时，fprintf 输出文件名行号，然后测试程序返回 1。
 */
#define CHECK(...)                                                  \
    do {                                                            \
        if (!(__VA_ARGS__)) {                                       \
            fprintf(stderr, "FAIL line %d: %s\n",                  \
                    __LINE__, #__VA_ARGS__);                        \
            return 1;                                               \
        }                                                           \
    } while (0)

static Point makePoint(int x, int y) {
    Point p;
    p.x = x;
    p.y = y;
    return p;
}

static int samePoint(Point a, Point b) {
    return a.x == b.x && a.y == b.y;
}

static Enemy makeEnemy(int id, Point pos) {
    Enemy enemy;
    enemy.id = id;
    enemy.pos = pos;
    enemy.home = pos;
    enemy.goal = pos;
    return enemy;
}

static Action makeAction(ActionType type, Point target) {
    Action action;
    action.type = type;
    action.target = target;
    return action;
}

static Item makeItem(Point pos, ItemType type) {
    Item item;
    item.pos = pos;
    item.type = type;
    item.collected = false;
    return item;
}

/* 先调用 public 的 c_str()，再使用你已经学过的 C 字符串函数 strstr。 */
static int containsText(const std::string& text, const char *part) {
    return strstr(text.c_str(), part) != NULL;
}

static int checkInitialWorld(const GameState& game) {
    CHECK(game.map.width == 30 && game.map.height == 20);
    CHECK(game.player.hp == PLAYER_MAX_HP && game.player.attack == PLAYER_ATTACK &&
          game.player.crystals == 0);
    CHECK(isWalkable(game.map, game.player.pos));
    CHECK(game.enemies.size() == 5 && game.items.size() == 11);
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
    CHECK(originalEnemy.id == 42 && originalEnemy.hp == ENEMY_MAX_HP &&
          originalEnemy.attack == ENEMY_ATTACK);
    CHECK(isWalkable(game.map, originalEnemy.pos) &&
          originalEnemy.pos != game.player.pos);
    int crystals = 0, heals = 0, strongHeals = 0, safeHeals = 0;
    int speeds = 0, invisible = 0;
    for (std::size_t i = 0; i < game.items.size(); ++i) {
        const Item& item = game.items[i];
        CHECK(!item.collected && !findPath(game.map, game.player.pos, item.pos).empty());
        CHECK(game.map.tiles[item.pos.y][item.pos.x] == Tile::Floor);
        for (const Enemy& enemy : game.enemies) CHECK(item.pos != enemy.pos);
        crystals += item.type == ItemType::Crystal;
        heals += item.type == ItemType::Heal;
        strongHeals += item.type == ItemType::Heal &&
                       item.healAmount == POTION_HEAL_AMOUNT;
        safeHeals += item.type == ItemType::Heal &&
                     item.healAmount == SAFE_POTION_HEAL_AMOUNT;
        speeds += item.type == ItemType::Speed;
        invisible += item.type == ItemType::Invisibility;
        for (std::size_t j = i + 1; j < game.items.size(); ++j)
            CHECK(game.items[i].pos != game.items[j].pos);
    }
    CHECK(crystals == REQUIRED_CRYSTALS && heals == 4 && speeds == 2 && invisible == 2);
    CHECK(strongHeals == 2 && safeHeals == 2);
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

static int checkMovementAndTurnContract() {
    GameState game = createGame();
    Point enemyStart = game.enemies[0].pos;
    Point target;
    int logCount;

    target = makePoint(0, 1);
    CHECK(!movePlayer(game, target));
    target = makePoint(-1, 1);
    CHECK(!movePlayer(game, target));

    target = makePoint(2, 2);
    CHECK(!movePlayer(game, target));
    target = makePoint(10, 1);
    CHECK(!movePlayer(game, target));
    CHECK(!movePlayer(game, game.player.pos));

    target = makePoint(2, 1);
    CHECK(movePlayer(game, target));
    CHECK(game.turn == 0); /* 移动助手本身不增加回合。 */

    updateGame(game, Command::Left);
    CHECK(samePoint(game.player.pos, makePoint(1, 1)));
    CHECK(game.turn == 1);

    updateGame(game, Command::Up);
    CHECK(samePoint(game.player.pos, makePoint(1, 1)));
    CHECK(game.turn == 2);

    updateGame(game, Command::Wait);
    CHECK(game.turn == 3);
    CHECK(samePoint(game.enemies[0].pos, enemyStart));

    updateGame(game, Command::None);
    CHECK(game.turn == 3);

    target = makePoint(7, 3);
    CHECK(moveEnemy(game, 42, target));
    CHECK(samePoint(game.enemies[0].pos, makePoint(7, 3)));

    target = makePoint(8, 3);
    CHECK(!moveEnemy(game, 0, target));
    CHECK(!moveEnemy(game, 999, target));

    target = makePoint(9, 3);
    CHECK(!moveEnemy(game, 42, target));
    target = makePoint(8, 4);
    CHECK(!moveEnemy(game, 42, target));

    game.player.pos = makePoint(8, 3);
    target = makePoint(7, 3);
    CHECK(!movePlayer(game, target));
    target = makePoint(8, 3);
    CHECK(!moveEnemy(game, 42, target));

    target = makePoint(7, 4);
    game.enemies.push_back(makeEnemy(99, target));
    CHECK(!moveEnemy(game, 42, target));

    game.enemies.back().hp = 0;
    CHECK(moveEnemy(game, 42, target));
    game.enemies[0].hp = 0;
    target = makePoint(8, 4);
    CHECK(!moveEnemy(game, 42, target));

    target = makePoint(7, 3);
    CHECK(movePlayer(game, target)); /* 死亡敌人不阻挡玩家。 */

    game.player.pos = makePoint(14, 3);
    target = makePoint(15, 3);
    CHECK(!movePlayer(game, target));

    game.enemies[0].hp = 100;
    game.enemies[0].pos = makePoint(14, 4);
    target = makePoint(15, 4);
    CHECK(!moveEnemy(game, 42, target));

    logCount = (int)game.logs.size();
    addLog(game, "test log");
    CHECK((int)game.logs.size() == logCount + 1);
    CHECK(game.logs.back() == "test log");

    updateGame(game, Command::Quit);
    CHECK(game.result == GameResult::Quit);
    CHECK(game.turn == 3);

    updateGame(game, Command::Right);
    CHECK(samePoint(game.player.pos, makePoint(14, 3)));
    CHECK(game.turn == 3);

    target = makePoint(13, 3);
    CHECK(!movePlayer(game, target));
    target = makePoint(13, 4);
    CHECK(!moveEnemy(game, 42, target));
    CHECK(checkGameResult(game) == GameResult::Quit);
    return 0;
}

static int checkPlayerAttack() {
    GameState miss = createGame();
    GameState damage;

    updateGame(miss, Command::Attack);
    CHECK(miss.enemies[0].hp == ENEMY_MAX_HP);
    CHECK(miss.turn == 1);
    CHECK(containsText(miss.logs.back(), "no adjacent enemy"));

    damage = createGame();
    damage.player.pos = makePoint(5, 3);
    damage.enemies[0].pos = makePoint(6, 3);
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies.front().hp == ENEMY_MAX_HP - PLAYER_ATTACK);
    CHECK(damage.turn == 1);

    // 不喝药一直换血，玩家先倒下。
    for (int i = 1; i < 10; ++i) updateGame(damage, Command::Attack);
    // 不喝药只能攻击 5 次，普通敌人仍剩 40 点生命。
    CHECK(damage.result == GameResult::Lost && damage.enemies.front().hp == 40);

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
    // 三瓶药全部用完并击杀敌人后，玩家剩下 50 点生命。
    CHECK(damage.result == GameResult::Running && damage.player.hp == 50);
    CHECK(damage.enemies.front().hp == 0);
    bool defeated = false;
    for (const std::string& entry : damage.logs) {
        if (containsText(entry, "defeated")) defeated = true;
    }
    CHECK(defeated);
    const auto logCount = damage.logs.size();
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies.front().hp == 0);
    CHECK(damage.logs.size() == logCount + 1);

    damage.enemies.push_back(makeEnemy(43, {4, 3}));
    for (int i = 0; i < 3; ++i) updateGame(damage, Command::Attack);
    CHECK(damage.result == GameResult::Lost &&
          damage.enemies.back().hp == ENEMY_MAX_HP - 3 * PLAYER_ATTACK);

    GameState choose = createGame();
    choose.player.pos = {5, 3};
    choose.enemies.front().pos = {6, 3};
    choose.enemies.push_back(makeEnemy(7, {5, 4}));
    choose.enemies.back().hp = 50;
    playerAttack(choose);
    CHECK(choose.enemies.front().hp == ENEMY_MAX_HP);
    CHECK(choose.enemies.back().hp == 50 - PLAYER_ATTACK);

    GameState ambusher = createGame();
    ambusher.player.pos = {5, 3};
    ambusher.enemies = {makeEnemy(45, {6, 3})};
    ambusher.enemies.front().type = EnemyType::Ambusher;
    ambusher.enemies.front().hp = 50;
    for (int i = 0; i < 4; ++i) updateGame(ambusher, Command::Attack);
    CHECK(ambusher.result == GameResult::Running &&
          ambusher.player.hp == PLAYER_MAX_HP - 3 * ENEMY_ATTACK);
    CHECK(ambusher.enemies.front().hp == 0);
    return 0;
}

static int checkEnemyActions() {
    GameState attack = createGame();
    GameState farAway = createGame();
    GameState wrongTarget = createGame();
    GameState lethal = createGame();
    GameState heal = createGame();
    Action action;

    attack.player.pos = makePoint(5, 3);
    attack.enemies[0].pos = makePoint(6, 3);
    action = makeAction(ActionType::Attack, attack.player.pos);
    executeAction(attack, 42, action);
    CHECK(attack.player.hp == PLAYER_MAX_HP - ENEMY_ATTACK);
    CHECK(attack.result == GameResult::Running);

    action = makeAction(ActionType::Attack, farAway.player.pos);
    executeAction(farAway, 42, action);
    CHECK(farAway.player.hp == 100);
    CHECK(containsText(farAway.logs.back(), "invalid"));

    wrongTarget.player.pos = makePoint(5, 3);
    wrongTarget.enemies[0].pos = makePoint(6, 3);
    action = makeAction(ActionType::Attack, makePoint(0, 0));
    executeAction(wrongTarget, 42, action);
    CHECK(wrongTarget.player.hp == 100);

    lethal.player.pos = makePoint(5, 3);
    lethal.player.hp = 5;
    lethal.enemies[0].pos = makePoint(6, 3);
    action = makeAction(ActionType::Attack, lethal.player.pos);
    executeAction(lethal, 42, action);
    CHECK(lethal.player.hp == 0);
    CHECK(lethal.result == GameResult::Lost);

    heal.enemies[0].hp = 40;
    action = makeAction(ActionType::Heal, heal.enemies[0].pos);
    executeAction(heal, 42, action);
    CHECK(heal.enemies[0].hp == 70);

    heal.enemies[0].hp = 90;
    action = makeAction(ActionType::Heal, heal.enemies[0].pos);
    executeAction(heal, 42, action);
    CHECK(heal.enemies[0].hp == ENEMY_MAX_HP);

    heal.enemies[0].hp = 20;
    action = makeAction(ActionType::Heal, makePoint(0, 0));
    executeAction(heal, 42, action);
    CHECK(heal.enemies[0].hp == 20);
    return 0;
}

static int checkEnemyEvenTurnMovement() {
    GameState direct = createGame();
    direct.enemies.front().pos = makePoint(5, 1);
    direct.enemies.front().home = makePoint(5, 1);
    direct.enemies.front().goal = makePoint(5, 1);

    direct.turn = 1;
    executeAction(direct, 42,
                  makeAction(ActionType::Move, makePoint(7, 1)));
    CHECK(samePoint(direct.enemies.front().pos, makePoint(5, 1)));
    CHECK(direct.enemies.front().path.empty());

    direct.turn = 2;
    executeAction(direct, 42,
                  makeAction(ActionType::Move, makePoint(7, 1)));
    CHECK(samePoint(direct.enemies.front().pos, makePoint(6, 1)));
    CHECK(direct.enemies.front().path.size() == 1);
    CHECK(samePoint(direct.enemies.front().path.front(), makePoint(7, 1)));

    GameState integration = createGame();
    integration.player.pos = makePoint(10, 3);
    updateGame(integration, Command::Wait);
    CHECK(integration.turn == 1);
    CHECK(samePoint(integration.enemies.front().pos, makePoint(6, 3)));

    updateGame(integration, Command::Wait);
    CHECK(integration.turn == 2);
    CHECK(samePoint(integration.enemies.front().pos, makePoint(7, 3)));
    return 0;
}

static int checkItemsAndEffects() {
    GameState crystal = createGame();
    GameState heal = createGame();
    GameState speed = createGame();
    GameState invisible = createGame();
    Item item;

    updateGame(crystal, Command::Right);
    updateGame(crystal, Command::Right);
    updateGame(crystal, Command::Right);
    CHECK(samePoint(crystal.player.pos, makePoint(4, 1)));
    CHECK(crystal.player.crystals == 1);
    CHECK(crystal.items[0].collected);
    CHECK(!crystal.items[1].collected);
    CHECK(!crystal.items[2].collected);

    heal.player.hp = 50;
    heal.items.push_back(makeItem(makePoint(1, 1), ItemType::Heal));
    collectItems(heal);
    CHECK(heal.player.hp == 80);
    CHECK(heal.items.back().collected);
    collectItems(heal);
    CHECK(heal.player.hp == 80);

    heal.player.hp = 50;
    item = makeItem(makePoint(1, 1), ItemType::Heal);
    item.healAmount = SAFE_POTION_HEAL_AMOUNT;
    heal.items.push_back(item);
    collectItems(heal);
    CHECK(heal.player.hp == 70);

    heal.player.hp = 90;
    heal.items.push_back(makeItem(makePoint(1, 1), ItemType::Heal));
    collectItems(heal);
    CHECK(heal.player.hp == 100);

    speed.items.push_back(makeItem(makePoint(1, 1), ItemType::Speed));
    collectItems(speed);
    CHECK(speed.player.speedTurns == 5);
    updateGame(speed, Command::Wait);
    CHECK(speed.player.speedTurns == 4);

    invisible.items.push_back(
        makeItem(makePoint(1, 1), ItemType::Invisibility)
    );
    collectItems(invisible);
    CHECK(invisible.player.invisibleTurns == 5);
    updateGame(invisible, Command::Wait);
    CHECK(invisible.player.invisibleTurns == 4);

    item = speed.items.back();
    CHECK(item.collected);
    return 0;
}

static int checkSpeedMovement() {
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
    CHECK(game.player.pos == Point{7, 1} &&
          game.player.hp == PLAYER_MAX_HP - ENEMY_ATTACK);
    game.enemies.clear();
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{5, 1} && game.player.speedTurns == 0);
    updateGame(game, Command::Left);
    CHECK(game.player.pos == Point{4, 1} && game.player.crystals == 1);
    return 0;
}

// 用实际按键验证两条固定路线。全程不攻击，只靠走位、等待和自动拾取。
static int checkLevelRoutes() {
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
    // 不观察敌人、沿用旧路线的玩家会被新版敌人击杀。
    game = createRandomGame(3);
    play("sddsssdsssssdawwwwwwdddddddddswdsddddddsddssssaaaaasaasssssddddddssdddsd");
    CHECK(game.result == GameResult::Lost);

    // 认真规划路线、利用地形和潜行时，仍能无伤通关。
    game = createRandomGame(3);
    play("sddsssdssasssda wwwwwddddddwdddwsddddddddds d ssaassaaaaaassssssddddssdddddsd");
    CHECK(game.result == GameResult::Won &&
          game.player.hp == PLAYER_MAX_HP);
    for (const Enemy& enemy : game.enemies) CHECK(enemy.hp == enemy.maxHp);
    return 0;
}

static int checkGameResults() {
    GameState running = createGame();
    GameState win = createGame();
    GameState finished;
    GameState alreadyDead = createGame();
    int turnBefore;

    CHECK(checkGameResult(running) == GameResult::Running);
    running.player.hp = 0;
    CHECK(checkGameResult(running) == GameResult::Lost);

    win.player.crystals = REQUIRED_CRYSTALS;
    win.player.pos = makePoint(28, 18);
    CHECK(win.map.tiles[18][28] == Tile::Exit);
    CHECK(checkGameResult(win) == GameResult::Won);

    win.player.crystals = REQUIRED_CRYSTALS - 1;
    CHECK(checkGameResult(win) == GameResult::Running);

    win.player.crystals = REQUIRED_CRYSTALS;
    win.player.hp = 0;
    CHECK(checkGameResult(win) == GameResult::Lost);

    finished = win;
    finished.result = GameResult::Won;
    turnBefore = finished.turn;
    updateGame(finished, Command::Wait);
    CHECK(finished.turn == turnBefore);

    alreadyDead.player.hp = 0;
    updateGame(alreadyDead, Command::None);
    CHECK(alreadyDead.result == GameResult::Lost);
    CHECK(alreadyDead.turn == 0);
    return 0;
}

int main() {
    if (checkInitialWorld(createGame()) != 0) return 1;
    if (checkRandomLevels() != 0) return 1;
    if (checkMovementAndTurnContract() != 0) return 1;
    if (checkPlayerAttack() != 0) return 1;
    if (checkEnemyActions() != 0) return 1;
    if (checkEnemyEvenTurnMovement() != 0) return 1;
    if (checkItemsAndEffects() != 0) return 1;
    if (checkSpeedMovement() != 0) return 1;
    if (checkLevelRoutes() != 0) return 1;
    if (checkGameResults() != 0) return 1;

    printf("PASS core movement, combat, items, turn order and victory rules.\n");
    return 0;
}
