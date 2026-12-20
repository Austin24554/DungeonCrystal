#include "game.h"
#include "ai.h"
#include "map.h"
#include <random>

#include <stdio.h>
#include <stdlib.h>

/*
 * 这个文件采用接近 C 语言的写法：
 * 1. 普通循环和数组下标；
 * 2. char 数组配合 snprintf 生成日志；
 * 3. 单项链表串联 Enemy*；
 * 4. 指针和结构体保存数据。
 *
 * game.h 中的 GameState& 是公共接口，不能改动。
 * 因此它仍然保留在函数参数中，但内部大部分逻辑不再使用复杂的 C++ 写法。
 */

static const int ENEMY_HEAL_AMOUNT = 30;
static const int ITEM_EFFECT_DURATION = 5;

/* 单向链表结点。它不保存敌人副本，只保存 Enemy 结构体的地址。 */
struct EnemyNode {
    Enemy *enemy;
    EnemyNode *next;
};

static Point makePoint(int x, int y) {
    Point p;
    p.x = x;
    p.y = y;
    return p;
}

static int samePoint(Point a, Point b) {
    return a.x == b.x && a.y == b.y;
}

/*
 * 把 game.enemies 中的元素逐个串成链表。
 * 这里使用 malloc/free，写法接近 C 语言链表。
 */
static EnemyNode *buildEnemyList(GameState& game) {
    EnemyNode *head = NULL;
    EnemyNode *tail = NULL;

    for (int i = 0; i < (int)game.enemies.size(); i++) {
        EnemyNode *node = (EnemyNode *)malloc(sizeof(EnemyNode));
        if (node == NULL) break;

        node->enemy = &game.enemies[i];
        node->next = NULL;

        if (head == NULL) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
    }
    return head;
}

static void freeEnemyList(EnemyNode *head) {
    while (head != NULL) {
        EnemyNode *next = head->next;
        free(head);
        head = next;
    }
}

static Enemy *findEnemy(GameState& game, int id) {
    for (int i = 0; i < (int)game.enemies.size(); i++) {
        if (game.enemies[i].id == id) {
            return &game.enemies[i];
        }
    }
    return NULL;
}

static int hasLivingEnemy(const GameState& game, Point pos) {
    for (int i = 0; i < (int)game.enemies.size(); i++) {
        Enemy *enemy = (Enemy *)&game.enemies[i];
        if (enemy->hp > 0 && samePoint(enemy->pos, pos)) {
            return 1;
        }
    }
    return 0;
}

/*
 * 在相邻且存活的敌人中选择 HP 最低者。
 * HP 相同就选择 id 较小者，保证每次结果一致。
 */
static Enemy *findPlayerAttackTarget(GameState& game) {
    Enemy *target = NULL;
    EnemyNode *head = buildEnemyList(game);
    EnemyNode *node = head;

    while (node != NULL) {
        Enemy *enemy = node->enemy;
        int nextIsBetter = 0;

        if (enemy->hp > 0 &&
            getDistance(game.player.pos, enemy->pos) == 1) {
            if (target == NULL || enemy->hp < target->hp) {
                nextIsBetter = 1;
            } else if (enemy->hp == target->hp &&
                       enemy->id < target->id) {
                nextIsBetter = 1;
            }
        }

        if (nextIsBetter) {
            target = enemy;
        }
        node = node->next;
    }

    freeEnemyList(head);
    return target;
}

static void dealDamage(int *hp, int damage) {
    if (hp == NULL || damage <= 0 || *hp <= 0) return;

    if (damage >= *hp) {
        *hp = 0;
    } else {
        *hp = *hp - damage;
    }
}

static void tickTemporaryEffects(GameState& game) {
    if (game.player.invisibleTurns > 0) game.player.invisibleTurns--;
}

static Enemy makeEnemy(int id, EnemyType type, Point home,
                       int hp = ENEMY_MAX_HP) {
    Enemy enemy;
    enemy.id = id;
    enemy.type = type;
    enemy.hp = enemy.maxHp = hp;
    enemy.pos = enemy.home = enemy.goal = home;
    return enemy;
}

static void walkPlayer(GameState& game, Point direction) {
    int steps = game.player.speedTurns > 0 ? 2 : 1;

    for (int i = 0; i < steps; i++) {
        Point pos = game.player.pos;
        Point next = makePoint(pos.x + direction.x, pos.y + direction.y);

        if (!movePlayer(game, next)) {
            if (i == 0) addLog(game, "Blocked.");
            return;
        }
        // 加速时也不能越过出口或道具，拾取和胜负由回合流程统一处理。
        if (game.map.tiles[next.y][next.x] == Tile::Exit) return;
        for (int j = 0; j < (int)game.items.size(); j++) {
            if (!game.items[j].collected &&
                samePoint(game.items[j].pos, next)) return;
        }
    }
}

/* 只负责把已经存在的 C 字符串转换成公共接口要求的 std::string。 */
static void addCStringLog(GameState& game, const char *text) {
    addLog(game, std::string(text));
}

GameState createGame() {
    GameState game;
    game.map = generateMap(MAP_WIDTH, MAP_HEIGHT);
    game.player.pos = makePoint(1, 1);
    game.enemies = {
        makeEnemy(42, EnemyType::Hunter, makePoint(6, 3)),
        makeEnemy(43, EnemyType::Guardian, makePoint(11, 8)),
        makeEnemy(44, EnemyType::Fleeing, makePoint(7, 13)),
        // 伏击者与东侧守卫相距 6 格，可以互相传递情报。
        // 南路可能同时被三人夹击，伏击者只有普通敌人一半的血量。
        makeEnemy(45, EnemyType::Ambusher, makePoint(21, 13), 50),
        makeEnemy(46, EnemyType::Guardian, makePoint(25, 15))
    };
    game.items = {
        {makePoint(4, 1), ItemType::Crystal},
        {makePoint(10, 8), ItemType::Crystal},
        {makePoint(24, 15), ItemType::Crystal},
        {makePoint(7, 5), ItemType::Heal},
        {makePoint(2, 8), ItemType::Heal, false, SAFE_POTION_HEAL_AMOUNT},
        {makePoint(8, 15), ItemType::Heal},
        {makePoint(26, 8), ItemType::Heal, false, SAFE_POTION_HEAL_AMOUNT},
        {makePoint(17, 5), ItemType::Speed},
        {makePoint(13, 13), ItemType::Speed},
        {makePoint(4, 8), ItemType::Invisibility},
        {makePoint(19, 11), ItemType::Invisibility}
    };
    addCStringLog(game, "Collect 3 crystals, then reach the exit.");
    return game;
}

GameState createRandomGame(unsigned seed) {
    GameState game;
    std::vector<Point> rooms;
    game.map = generateRandomMap(seed, rooms);
    game.player.pos = {1, 1};
    std::mt19937 random(seed + 1);
    // 房间编号如下。三枚晶石分区放置，出生房和出口房留空。
    //  0  1  2  3
    //  4  5  6  7
    //  8  9 10 11
    int first = random() % 2 ? 1 : 4;
    int second = 2 + 3 * (random() % 3);
    int third = random() % 2 ? 7 : 10;
    int side = first == 1 ? 4 : 1;
    int bypass = third == 7 ? 10 : 7;
    const Point a = rooms[first], b = rooms[second], c = rooms[third];
    game.items = {
        {a, ItemType::Crystal}, {b, ItemType::Crystal}, {c, ItemType::Crystal},
        {{a.x - 1, a.y + 1}, ItemType::Heal},
        {{b.x + 1, b.y + 1}, ItemType::Heal},
        {rooms[3], ItemType::Heal, false, SAFE_POTION_HEAL_AMOUNT},
        {{rooms[3].x + 1, rooms[3].y + 1}, ItemType::Heal,
         false, SAFE_POTION_HEAL_AMOUNT},
        {rooms[side], ItemType::Speed}, {rooms[9], ItemType::Speed},
        {rooms[second == 5 ? 2 : 5], ItemType::Invisibility},
        {rooms[bypass], ItemType::Invisibility}
    };

    // 每个房间中心周围至少有 3 x 3 格空地。巡逻线避开正中的道具。
    auto addPatrol = [&](int id, EnemyType type, int room, int hp) {
        Point p = rooms[room];
        Enemy enemy = makeEnemy(id, type, {p.x + 1, p.y - 1}, hp);
        enemy.patrolEnd = {p.x - 1, p.y - 1};
        game.enemies.push_back(enemy);
    };
    addPatrol(42, EnemyType::Hunter, first, ENEMY_MAX_HP);
    addPatrol(43, EnemyType::Guardian, second, ENEMY_MAX_HP);
    addPatrol(44, EnemyType::Fleeing, 9, ENEMY_MAX_HP);
    addPatrol(45, EnemyType::Ambusher, 6, 50);
    addPatrol(46, EnemyType::Guardian, third, ENEMY_MAX_HP);
    addLog(game, "Map #" + std::to_string(seed) + " | Collect 3 crystals and escape.");
    return game;
}

bool movePlayer(GameState& game, Point target) {
    if (game.result != GameResult::Running) return false;
    if (game.player.hp <= 0) return false;
    if (!isWalkable(game.map, game.player.pos)) return false;
    if (getDistance(game.player.pos, target) != 1) return false;
    if (!isWalkable(game.map, target)) return false;
    if (hasLivingEnemy(game, target)) return false;

    game.player.pos = target;
    return true;
}

bool moveEnemy(GameState& game, int enemyId, Point target) {
    Enemy *enemy = findEnemy(game, enemyId);

    if (game.result != GameResult::Running) return false;
    if (enemy == NULL) return false;
    if (enemy->hp <= 0) return false;
    if (!isWalkable(game.map, enemy->pos)) return false;
    if (getDistance(enemy->pos, target) != 1) return false;
    if (!isWalkable(game.map, target)) return false;
    if (samePoint(target, game.player.pos)) return false;
    if (hasLivingEnemy(game, target)) return false;

    enemy->pos = target;
    return true;
}

void playerAttack(GameState& game) {
    Enemy *target;
    char message[256];

    if (game.result != GameResult::Running) return;
    if (game.player.hp <= 0) return;

    target = findPlayerAttackTarget(game);
    if (target == NULL) {
        addCStringLog(game, "Player attack missed: no adjacent enemy.");
        return;
    }

    dealDamage(&target->hp, game.player.attack);
    snprintf(message, sizeof(message),
             "Player hit enemy %d for %d damage. Enemy HP: %d.",
             target->id, game.player.attack, target->hp);
    addCStringLog(game, message);

    if (target->hp == 0) {
        snprintf(message, sizeof(message),
                 "Enemy %d was defeated.", target->id);
        addCStringLog(game, message);
    }
}

void executeAction(GameState& game, int enemyId, const Action& action) {
    Enemy *enemy = findEnemy(game, enemyId);
    char message[256];

    if (enemy == NULL) return;
    if (enemy->hp <= 0) return;
    if (game.result != GameResult::Running) return;

    if (action.type == ActionType::Wait) {
        return;
    }

    enemy->path.clear();

    if (action.type == ActionType::Move) {
        Point next;
        Point avoid = makePoint(-1, -1);

        // 偶数回合才允许敌人移动；奇数回合清掉旧路径并保持原地。
        if (game.turn % 2 != 0) {
            enemy->path.clear();
            return;
        }

        if (enemy->type == EnemyType::Ambusher &&
            enemy->state == EnemyState::Chase) {
            if (enemy->perception.seesPlayer) {
                avoid = enemy->perception.playerPos;
            } else {
                avoid = enemy->memory.lastSeen;
            }
        }

        enemy->path = findPath(enemyRoutes(game, *enemy, avoid),
                               enemy->pos, action.target);
        if (enemy->path.empty()) {
            return;
        }

        next = enemy->path.front();
        if (moveEnemy(game, enemyId, next)) {
            enemy->path.erase(enemy->path.begin());
        } else {
            enemy->path.clear();
            snprintf(message, sizeof(message),
                     "Enemy %d movement was blocked.", enemyId);
            addCStringLog(game, message);
        }
        return;
    }

    if (action.type == ActionType::Attack) {
        if (game.player.hp <= 0 ||
            !samePoint(action.target, game.player.pos) ||
            getDistance(enemy->pos, game.player.pos) != 1) {
            snprintf(message, sizeof(message),
                     "Enemy %d attack target is invalid.", enemyId);
            addCStringLog(game, message);
            return;
        }

        dealDamage(&game.player.hp, enemy->attack);
        snprintf(message, sizeof(message),
                 "Enemy %d hit player for %d damage. Player HP: %d.",
                 enemyId, enemy->attack, game.player.hp);
        addCStringLog(game, message);
        game.result = checkGameResult(game);
        return;
    }

    if (action.type == ActionType::Heal) {
        if (!samePoint(action.target, enemy->pos) || enemy->hp <= 0) {
            snprintf(message, sizeof(message),
                     "Enemy %d heal target is invalid.", enemyId);
            addCStringLog(game, message);
            return;
        }

        if (enemy->hp >= enemy->maxHp) {
            snprintf(message, sizeof(message),
                     "Enemy %d is already at full HP.", enemyId);
            addCStringLog(game, message);
            return;
        }

        enemy->hp = enemy->hp + ENEMY_HEAL_AMOUNT;
        if (enemy->hp > enemy->maxHp) {
            enemy->hp = enemy->maxHp;
        }

        snprintf(message, sizeof(message),
                 "Enemy %d healed to %d HP.", enemyId, enemy->hp);
        addCStringLog(game, message);
    }
}

void collectItems(GameState& game) {
    char message[256];

    if (game.result != GameResult::Running) return;

    for (int i = 0; i < (int)game.items.size(); i++) {
        Item *item = &game.items[i];
        int oldHp;

        if (item->collected) continue;
        if (!samePoint(item->pos, game.player.pos)) continue;

        item->collected = true;

        if (item->type == ItemType::Crystal) {
            if (game.player.crystals < REQUIRED_CRYSTALS) {
                game.player.crystals++;
            }
            snprintf(message, sizeof(message),
                     "Crystal collected: %d/%d.",
                     game.player.crystals, REQUIRED_CRYSTALS);
            addCStringLog(game, message);
        } else if (item->type == ItemType::Heal) {
            oldHp = game.player.hp;
            game.player.hp = game.player.hp + item->healAmount;
            if (game.player.hp > game.player.maxHp) {
                game.player.hp = game.player.maxHp;
            }
            snprintf(message, sizeof(message),
                     "Healing potion collected: HP %d -> %d.",
                     oldHp, game.player.hp);
            addCStringLog(game, message);
        } else if (item->type == ItemType::Speed) {
            game.player.speedTurns =
                game.player.speedTurns + ITEM_EFFECT_DURATION;
            snprintf(message, sizeof(message),
                     "Speed item collected: %d speed turns remaining.",
                     game.player.speedTurns);
            addCStringLog(game, message);
        } else if (item->type == ItemType::Invisibility) {
            game.player.invisibleTurns =
                game.player.invisibleTurns + ITEM_EFFECT_DURATION;
            snprintf(message, sizeof(message),
                     "Invisibility item collected: %d invisible turns remaining.",
                     game.player.invisibleTurns);
            addCStringLog(game, message);
        }
    }
}

GameResult checkGameResult(const GameState& game) {
    Point playerPos = game.player.pos;

    if (game.result != GameResult::Running) return game.result;
    if (game.player.hp <= 0) return GameResult::Lost;
    if (game.player.crystals < REQUIRED_CRYSTALS) {
        return GameResult::Running;
    }
    if (!isInside(game.map, playerPos)) return GameResult::Running;

    if (game.map.tiles[playerPos.y][playerPos.x] == Tile::Exit) {
        return GameResult::Won;
    }
    return GameResult::Running;
}

void addLog(GameState& game, const std::string& message) {
    /*
     * GameState.logs 的公共类型是 std::string 数组，所以这里保留 push_back。
     * 其他函数已经尽量先用 char 数组生成文字。
     */
    game.logs.push_back(message);
}

void updateGame(GameState& game, Command command) {
    Point target;
    EnemyNode *head;
    EnemyNode *node;

    if (game.result != GameResult::Running) return;
    game.result = checkGameResult(game);
    if (game.result != GameResult::Running) return;

    if (command == Command::Quit) {
        game.result = GameResult::Quit;
        return;
    }
    if (command == Command::None) return;

    switch (command) {
    case Command::Up: walkPlayer(game, makePoint(0, -1)); break;
    case Command::Down: walkPlayer(game, makePoint(0, 1)); break;
    case Command::Left: walkPlayer(game, makePoint(-1, 0)); break;
    case Command::Right: walkPlayer(game, makePoint(1, 0)); break;
    case Command::Attack: playerAttack(game); break;
    case Command::Wait: break;
    default: return;
    }

    // 加速从下一件道具拾取后开始计算；本回合先消耗已有次数。
    if (game.player.speedTurns > 0) --game.player.speedTurns;
    // 玩家行动完成后立即结算道具和胜负，成功逃离后敌人不能再行动。
    collectItems(game);
    game.turn++;
    game.result = checkGameResult(game);
    if (game.result != GameResult::Running) return;

    /*
     * 用单向链表遍历敌人。
     * 第一遍：所有活敌人更新感知和记忆。
     */
    head = buildEnemyList(game);
    node = head;
    while (node != NULL) {
        Enemy *enemy = node->enemy;
        if (enemy->hp > 0) {
            enemy->perception = updatePerception(*enemy, game);
            updateMemory(*enemy, game.turn);
        }
        node = node->next;
    }

    shareInformation(game.enemies, game.turn);

    /* 第二遍：逐个产生 Action 并执行。 */
    node = head;
    while (node != NULL) {
        Enemy *enemy;
        Action action;

        if (game.result != GameResult::Running) break;
        enemy = node->enemy;
        if (enemy->hp > 0) {
            action = makeDecision(*enemy, game);
            executeAction(game, enemy->id, action);
        }
        node = node->next;
    }

    freeEnemyList(head);
    tickTemporaryEffects(game);
    game.result = checkGameResult(game);
}
