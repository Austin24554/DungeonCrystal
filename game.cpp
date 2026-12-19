#include "game.h"
#include "ai.h"
#include "map.h"
#include <random>

namespace {
constexpr int POTION_HEAL_AMOUNT = 30;
constexpr int ENEMY_HEAL_AMOUNT = 30;
constexpr int ITEM_EFFECT_DURATION = 5;

Enemy* findEnemy(GameState& game, int id) {
    for (Enemy& enemy : game.enemies) {
        if (enemy.id == id) return &enemy;
    }
    return nullptr;
}

bool hasLivingEnemy(const GameState& game, Point pos) {
    for (const Enemy& enemy : game.enemies) {
        if (enemy.hp > 0 && enemy.pos == pos) return true;
    }
    return false;
}

Enemy* findPlayerAttackTarget(GameState& game) {
    Enemy* target = nullptr;
    for (Enemy& enemy : game.enemies) {
        if (enemy.hp <= 0 || getDistance(game.player.pos, enemy.pos) != 1)
            continue;
        if (target == nullptr || enemy.hp < target->hp ||
            (enemy.hp == target->hp && enemy.id < target->id)) {
            target = &enemy;
        }
    }
    return target;
}

void dealDamage(int& hp, int damage) {
    if (damage <= 0 || hp <= 0) return;
    hp = damage >= hp ? 0 : hp - damage;
}

Enemy makeEnemy(int id, EnemyType type, Point home, int hp = ENEMY_MAX_HP) {
    Enemy enemy;
    enemy.id = id;
    enemy.type = type;
    enemy.hp = enemy.maxHp = hp;
    enemy.pos = enemy.home = enemy.goal = home;
    return enemy;
}

void walkPlayer(GameState& game, Point direction) {
    const int steps = game.player.speedTurns > 0 ? 2 : 1;
    for (int i = 0; i < steps; ++i) {
        const Point pos = game.player.pos;
        const Point next{pos.x + direction.x, pos.y + direction.y};
        if (!movePlayer(game, next)) {
            if (i == 0) addLog(game, "Blocked.");
            return;
        }
        // 加速时也不能越过出口或道具，拾取和胜负由回合流程统一处理。
        if (game.map.tiles[next.y][next.x] == Tile::Exit) return;
        for (const Item& item : game.items) {
            if (!item.collected && item.pos == next) return;
        }
    }
}
}

GameState createGame() {
    GameState game;
    game.map = generateMap(MAP_WIDTH, MAP_HEIGHT);
    game.player.pos = {1, 1};
    game.enemies = {
        makeEnemy(42, EnemyType::Hunter, {6, 3}),
        makeEnemy(43, EnemyType::Guardian, {11, 8}),
        makeEnemy(44, EnemyType::Fleeing, {7, 13}),
        // 伏击者与东侧守卫相距 6 格，可以互相传递情报。
        // 南路可能同时被三人夹击，伏击者只有普通敌人一半的血量。
        makeEnemy(45, EnemyType::Ambusher, {21, 13}, 50),
        makeEnemy(46, EnemyType::Guardian, {25, 15})
    };
    game.items = {
        {{4, 1}, ItemType::Crystal}, {{10, 8}, ItemType::Crystal},
        {{24, 15}, ItemType::Crystal},
        {{7, 5}, ItemType::Heal}, {{8, 15}, ItemType::Heal}, {{26, 8}, ItemType::Heal},
        {{17, 5}, ItemType::Speed}, {{13, 13}, ItemType::Speed},
        {{4, 8}, ItemType::Invisibility}, {{19, 11}, ItemType::Invisibility}
    };
    addLog(game, "Collect 3 crystals, then reach the exit.");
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
        {{b.x + 1, b.y + 1}, ItemType::Heal}, {rooms[3], ItemType::Heal},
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
    addPatrol(42, EnemyType::Hunter, first, 100);
    addPatrol(43, EnemyType::Guardian, second, 100);
    addPatrol(44, EnemyType::Fleeing, 9, 100);
    addPatrol(45, EnemyType::Ambusher, 6, 50);
    addPatrol(46, EnemyType::Guardian, third, 100);
    addLog(game, "Map #" + std::to_string(seed) + " | Collect 3 crystals and escape.");
    return game;
}

bool movePlayer(GameState& game, Point target) {
    if (game.result != GameResult::Running || game.player.hp <= 0 ||
        !isWalkable(game.map, game.player.pos) ||
        getDistance(game.player.pos, target) != 1 ||
        !isWalkable(game.map, target) || hasLivingEnemy(game, target)) return false;
    game.player.pos = target;
    return true;
}

bool moveEnemy(GameState& game, int enemyId, Point target) {
    Enemy* enemy = findEnemy(game, enemyId);
    if (game.result != GameResult::Running || enemy == nullptr ||
        enemy->hp <= 0 || !isWalkable(game.map, enemy->pos) ||
        getDistance(enemy->pos, target) != 1 || !isWalkable(game.map, target) ||
        target == game.player.pos || hasLivingEnemy(game, target)) return false;
    enemy->pos = target;
    return true;
}

void playerAttack(GameState& game) {
    if (game.result != GameResult::Running || game.player.hp <= 0) return;
    Enemy* target = findPlayerAttackTarget(game);
    if (target == nullptr) {
        addLog(game, "Player attack missed: no adjacent enemy.");
        return;
    }

    const int enemyId = target->id;
    dealDamage(target->hp, game.player.attack);
    addLog(game, "Player hit enemy " + std::to_string(enemyId) + " for " +
                 std::to_string(game.player.attack) + " damage. Enemy HP: " +
                 std::to_string(target->hp) + ".");
    if (target->hp == 0) {
        addLog(game, "Enemy " + std::to_string(enemyId) + " was defeated.");
    }
}

void executeAction(GameState& game, int enemyId, const Action& action) {
    Enemy* enemy = findEnemy(game, enemyId);
    if (enemy == nullptr || enemy->hp <= 0 ||
        game.result != GameResult::Running) return;
    enemy->path.clear();
    switch (action.type) {
    case ActionType::Wait:
        break;
    case ActionType::Move: {
        // C 拥有实际路径和坐标写权限；即使目标很远，也最多执行一步。
        Point avoid{-1, -1};
        if (enemy->type == EnemyType::Ambusher && enemy->state == EnemyState::Chase)
            avoid = enemy->perception.seesPlayer ? enemy->perception.playerPos : enemy->memory.lastSeen;
        enemy->path = findPath(enemyRoutes(game, *enemy, avoid), enemy->pos, action.target);
        if (!enemy->path.empty()) {
            const Point next = enemy->path.front();
            if (moveEnemy(game, enemyId, next)) {
                enemy->path.erase(enemy->path.begin());
            } else {
                // 例如隐身的玩家挡住了去路，下回合再规划。
                enemy->path.clear();
                addLog(game, "Enemy " + std::to_string(enemyId) +
                             " movement was blocked.");
            }
        }
        break;
    }
    case ActionType::Attack:
        if (game.player.hp <= 0 || action.target != game.player.pos ||
            getDistance(enemy->pos, game.player.pos) != 1) {
            addLog(game, "Enemy " + std::to_string(enemyId) +
                         " attack target is invalid.");
            break;
        }
        dealDamage(game.player.hp, enemy->attack);
        addLog(game, "Enemy " + std::to_string(enemyId) + " hit player for " +
                     std::to_string(enemy->attack) + " damage. Player HP: " +
                     std::to_string(game.player.hp) + ".");
        game.result = checkGameResult(game);
        break;
    case ActionType::Heal:
        if (action.target != enemy->pos || enemy->hp <= 0) {
            addLog(game, "Enemy " + std::to_string(enemyId) +
                         " heal target is invalid.");
            break;
        }
        if (enemy->hp >= enemy->maxHp) {
            addLog(game, "Enemy " + std::to_string(enemyId) +
                         " is already at full HP.");
            break;
        }
        enemy->hp += ENEMY_HEAL_AMOUNT;
        if (enemy->hp > enemy->maxHp) enemy->hp = enemy->maxHp;
        addLog(game, "Enemy " + std::to_string(enemyId) + " healed to " +
                     std::to_string(enemy->hp) + " HP.");
        break;
    }
}

void collectItems(GameState& game) {
    if (game.result != GameResult::Running) return;
    for (Item& item : game.items) {
        if (item.collected || item.pos != game.player.pos) continue;

        item.collected = true;
        switch (item.type) {
        case ItemType::Crystal:
            if (game.player.crystals < REQUIRED_CRYSTALS)
                ++game.player.crystals;
            addLog(game, "Crystal collected: " +
                         std::to_string(game.player.crystals) + "/" +
                         std::to_string(REQUIRED_CRYSTALS) + ".");
            break;
        case ItemType::Heal: {
            const int oldHp = game.player.hp;
            game.player.hp += POTION_HEAL_AMOUNT;
            if (game.player.hp > game.player.maxHp)
                game.player.hp = game.player.maxHp;
            addLog(game, "Healing potion collected: HP " +
                         std::to_string(oldHp) + " -> " +
                         std::to_string(game.player.hp) + ".");
            break;
        }
        case ItemType::Speed:
            game.player.speedTurns += ITEM_EFFECT_DURATION;
            addLog(game, "Speed item collected: " +
                         std::to_string(game.player.speedTurns) +
                         " speed turns remaining.");
            break;
        case ItemType::Invisibility:
            game.player.invisibleTurns += ITEM_EFFECT_DURATION;
            addLog(game, "Invisibility item collected: " +
                         std::to_string(game.player.invisibleTurns) +
                         " invisible turns remaining.");
            break;
        }
    }
}

GameResult checkGameResult(const GameState& game) {
    if (game.result != GameResult::Running) return game.result;
    if (game.player.hp <= 0) return GameResult::Lost;
    if (game.player.crystals >= REQUIRED_CRYSTALS &&
        isInside(game.map, game.player.pos) &&
        game.map.tiles[game.player.pos.y][game.player.pos.x] == Tile::Exit) {
        return GameResult::Won;
    }
    return GameResult::Running;
}

void addLog(GameState& game, const std::string& message) {
    // 实施默认：目前不截断日志；显示层仅显示最近三条。
    game.logs.push_back(message);
}

void updateGame(GameState& game, Command command) {
    if (game.result != GameResult::Running) return;
    game.result = checkGameResult(game);
    if (game.result != GameResult::Running) return;
    if (command == Command::Quit) {
        game.result = GameResult::Quit;
        return;
    }
    if (command == Command::None) return;
    switch (command) {
    case Command::Up: walkPlayer(game, {0, -1}); break;
    case Command::Down: walkPlayer(game, {0, 1}); break;
    case Command::Left: walkPlayer(game, {-1, 0}); break;
    case Command::Right: walkPlayer(game, {1, 0}); break;
    case Command::Attack: playerAttack(game); break;
    case Command::Wait: break;
    default: return;
    }
    // 加速从下一次行动开始，隐身则从本回合敌人行动时就生效。
    if (game.player.speedTurns > 0) --game.player.speedTurns;
    // 玩家行动完成后立即结算道具和胜负，成功逃离后敌人不能再行动。
    collectItems(game);
    // 撞墙、攻击落空和等待也都消耗一回合；None/Quit 不耗回合。
    ++game.turn;
    game.result = checkGameResult(game);
    if (game.result != GameResult::Running) return;

    // 先让所有敌人完成本回合感知与记忆，再统一共享旧情报。
    for (auto& enemy : game.enemies) {
        if (enemy.hp <= 0) continue;
        enemy.perception = updatePerception(enemy, game);
        updateMemory(enemy, game.turn);
    }
    shareInformation(game.enemies, game.turn);

    // 然后逐个敌人作出并执行决策；一个敌人死亡或玩家失败后立即停止。
    for (std::size_t i = 0; i < game.enemies.size(); ++i) {
        if (game.result != GameResult::Running) break;
        if (game.enemies[i].hp <= 0) continue;
        const int enemyId = game.enemies[i].id;
        const Action action = makeDecision(game.enemies[i], game);
        executeAction(game, enemyId, action);
    }

    if (game.player.invisibleTurns > 0) --game.player.invisibleTurns;
    game.result = checkGameResult(game);
}
