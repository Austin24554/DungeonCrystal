#include "game.h"
#include "map.h"

#include <stdio.h>
#include <string.h>

/*
 * 测试仍然使用宏和普通函数。
 * 条件不成立时，fprintf 输出文件名行号，然后测试程序返回 1。
 */
#define CHECK(condition)                                            \
    do {                                                            \
        if (!(condition)) {                                         \
            fprintf(stderr, "FAIL line %d: %s\n",                  \
                    __LINE__, #condition);                          \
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

static int checkInitialWorld() {
    GameState game = createGame();
    Enemy originalEnemy;

    CHECK(game.map.width == 30 && game.map.height == 20);
    CHECK(game.player.hp == 100);
    CHECK(game.player.attack == 25);
    CHECK(game.player.crystals == 0);
    CHECK(isWalkable(game.map, game.player.pos));
    CHECK((int)game.enemies.size() == 1);
    CHECK((int)game.items.size() == 3);

    originalEnemy = game.enemies[0];
    CHECK(originalEnemy.id == 42);
    CHECK(originalEnemy.hp == 100);
    CHECK(originalEnemy.attack == 10);
    CHECK(isWalkable(game.map, originalEnemy.pos));
    CHECK(!samePoint(originalEnemy.pos, game.player.pos));

    for (int i = 0; i < (int)game.items.size(); i++) {
        Item *item = &game.items[i];

        CHECK(isWalkable(game.map, item->pos));
        CHECK(!samePoint(item->pos, game.player.pos));
        CHECK(!samePoint(item->pos, originalEnemy.pos));
        CHECK(item->type == ItemType::Crystal);
        CHECK(!item->collected);

        for (int j = i + 1; j < (int)game.items.size(); j++) {
            CHECK(!samePoint(item->pos, game.items[j].pos));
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

    game.enemies[1].hp = 0;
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
    GameState choose;
    int logCount;

    updateGame(miss, Command::Attack);
    CHECK(miss.enemies[0].hp == 100);
    CHECK(miss.turn == 1);
    CHECK(containsText(miss.logs.back(), "no adjacent enemy"));

    damage = createGame();
    damage.player.pos = makePoint(5, 3);
    damage.enemies[0].pos = makePoint(6, 3);
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies[0].hp == 75);
    CHECK(damage.turn == 1);

    for (int i = 1; i < 4; i++) {
        updateGame(damage, Command::Attack);
    }
    CHECK(damage.enemies[0].hp == 0);
    CHECK(containsText(damage.logs.back(), "defeated"));

    logCount = (int)damage.logs.size();
    updateGame(damage, Command::Attack);
    CHECK(damage.enemies[0].hp == 0);
    CHECK((int)damage.logs.size() == logCount + 1);

    choose = createGame();
    choose.player.pos = makePoint(5, 3);
    choose.enemies[0].pos = makePoint(6, 3);
    choose.enemies.push_back(makeEnemy(7, makePoint(5, 4)));
    choose.enemies[1].hp = 50;
    playerAttack(choose);
    CHECK(choose.enemies[0].hp == 100);
    CHECK(choose.enemies[1].hp == 25);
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
    CHECK(attack.player.hp == 90);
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
    CHECK(heal.enemies[0].hp == 100);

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
    if (checkInitialWorld() != 0) return 1;
    if (checkMovementAndTurnContract() != 0) return 1;
    if (checkPlayerAttack() != 0) return 1;
    if (checkEnemyActions() != 0) return 1;
    if (checkEnemyEvenTurnMovement() != 0) return 1;
    if (checkItemsAndEffects() != 0) return 1;
    if (checkGameResults() != 0) return 1;

    printf("PASS core movement, combat, items, turn order and victory rules.\n");
    return 0;
}
