#include "game.h"
#include "ai.h"
#include "map.h"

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

static const int POTION_HEAL_AMOUNT = 30;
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
    if (game.player.speedTurns > 0) game.player.speedTurns--;
    if (game.player.invisibleTurns > 0) game.player.invisibleTurns--;
}

/* 只负责把已经存在的 C 字符串转换成公共接口要求的 std::string。 */
static void addCStringLog(GameState& game, const char *text) {
    addLog(game, std::string(text));
}

GameState createGame() {
    GameState game;
    Point playerStart = makePoint(1, 1);
    Point enemyStart = makePoint(6, 3);

    Enemy enemy;
    Item initialItems[3];

    game.map = generateMap(MAP_WIDTH, MAP_HEIGHT);
    game.player.pos = playerStart;

    enemy.id = 42;
    enemy.pos = enemyStart;
    enemy.home = enemyStart;
    enemy.goal = enemyStart;
    game.enemies.push_back(enemy);

    initialItems[0].pos = makePoint(4, 1);
    initialItems[0].type = ItemType::Crystal;
    initialItems[0].collected = false;

    initialItems[1].pos = makePoint(10, 8);
    initialItems[1].type = ItemType::Crystal;
    initialItems[1].collected = false;

    initialItems[2].pos = makePoint(24, 15);
    initialItems[2].type = ItemType::Crystal;
    initialItems[2].collected = false;

    for (int i = 0; i < 3; i++) {
        game.items.push_back(initialItems[i]);
    }

    addCStringLog(game, "Collect 3 crystals, then reach the exit.");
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

    if (action.type == ActionType::Move) {
        Point next;

        // 偶数回合才允许敌人移动；奇数回合清掉旧路径并保持原地。
        if (game.turn % 2 != 0) {
            enemy->path.clear();
            return;
        }

        enemy->path = findPath(game.map, enemy->pos, action.target);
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
            game.player.hp = game.player.hp + POTION_HEAL_AMOUNT;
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

    target = game.player.pos;
    if (command == Command::Up) {
        target.y--;
    } else if (command == Command::Down) {
        target.y++;
    } else if (command == Command::Left) {
        target.x--;
    } else if (command == Command::Right) {
        target.x++;
    } else if (command == Command::Attack) {
        playerAttack(game);
    } else if (command == Command::Wait) {
        /* 等待只消耗回合，不改变位置。 */
    } else {
        return;
    }

    if (command == Command::Up || command == Command::Down ||
        command == Command::Left || command == Command::Right) {
        if (!movePlayer(game, target)) {
            addCStringLog(game, "Blocked.");
        }
    }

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
