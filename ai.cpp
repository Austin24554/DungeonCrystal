#include "ai.h"
#include "map.h"

namespace {
constexpr int GUARD_RADIUS = 4;
constexpr int SHARE_RANGE = 6;
constexpr Point directions[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

bool hasRecentMemory(const Memory& memory, int turn) {
    return memory.hasLastSeen && memory.lastSeenTurn >= 0 &&
           memory.lastSeenTurn <= turn &&
           turn - memory.lastSeenTurn < MEMORY_DURATION;
}

Action chooseAction(Enemy& enemy, EnemyState state, ActionType type, Point target) {
    enemy.state = state;
    enemy.goal = target;
    return {type, target};
}

Action moveToward(Enemy& enemy, const Map& map, EnemyState state, Point target) {
    if (target == enemy.pos || !isWalkable(map, target)) {
        return chooseAction(enemy, state, ActionType::Wait, enemy.pos);
    }
    // 给 C 模块最终目标，实际寻路和位置更新由回合流程处理。
    return chooseAction(enemy, state, ActionType::Move, target);
}

Action patrol(Enemy& enemy, const Map& map) {
    Point target = enemy.home;
    if (isWalkable(map, enemy.patrolEnd)) {
        if (enemy.pos == enemy.home ||
            (enemy.state == EnemyState::Patrol && enemy.goal == enemy.patrolEnd &&
             enemy.pos != enemy.patrolEnd)) {
            target = enemy.patrolEnd;
        }
    }
    return moveToward(enemy, map, EnemyState::Patrol, target);
}

// 先走到最后目击点，再每两回合检查一个方向。记忆过期后停止搜索。
Point searchNearby(Enemy& enemy, const GameState& game) {
    Point center = enemy.memory.lastSeen;
    if (enemy.searchStarted < enemy.memory.lastSeenTurn) {
        if (enemy.pos != center) return center;
        enemy.searchStarted = game.turn;
    }
    int first = (game.turn - enemy.searchStarted) / 2;
    for (int i = 0; i < 4; ++i) {
        Point d = directions[(first + i) % 4];
        Point p{center.x + d.x, center.y + d.y};
        if (!isWalkable(game.map, p)) continue;
        if (enemy.type == EnemyType::Guardian && getDistance(enemy.home, p) > GUARD_RADIUS)
            continue;
        return p;
    }
    return center;
}

// 队友正面追击时，伏击者选另一侧的相邻格堵路，不能穿过玩家或队友。
Point flankPoint(const Enemy& enemy, const GameState& game, Point target) {
    for (const Enemy& ally : game.enemies) {
        if (ally.id == enemy.id || ally.hp <= 0 || !ally.perception.seesPlayer ||
            ally.perception.playerPos != target || getDistance(ally.pos, enemy.pos) > SHARE_RANGE)
            continue;
        if (ally.type == EnemyType::Guardian && getDistance(ally.home, target) > GUARD_RADIUS)
            continue;
        Map routes = enemyRoutes(game, enemy, target);
        Point best = target;
        int bestScore = -1000;
        for (Point d : directions) {
            Point p{target.x + d.x, target.y + d.y};
            if (getDistance(ally.pos, p) < getDistance(ally.pos, target)) continue;
            Path path = findPath(routes, enemy.pos, p);
            if (path.empty() || path.size() > SHARE_RANGE) continue;
            int score = getDistance(ally.pos, p) * 2 - static_cast<int>(path.size());
            if (score > bestScore) {
                best = p;
                bestScore = score;
            }
        }
        return best;
    }
    return target;
}
}

Perception updatePerception(const Enemy& enemy, const GameState& game) {
    const Player& player = game.player;
    if (enemy.hp <= 0 || player.hp <= 0 || player.invisibleTurns > 0) {
        return {};
    }

    const int distance = getDistance(enemy.pos, player.pos);
    if (distance > enemy.viewRange || !isWalkable(game.map, enemy.pos) ||
        !isWalkable(game.map, player.pos)) {
        return {};
    }
    // 四方向相邻的两个可走格之间没有墙，更远的视线交给地图模块。
    if (distance > 1 && !hasLineOfSight(game.map, enemy.pos, player.pos)) {
        return {};
    }
    return {true, player.pos, distance};
}

void updateMemory(Enemy& enemy, int currentTurn) {
    if (enemy.hp <= 0) return;

    if (enemy.perception.seesPlayer) {
        enemy.memory = {true, enemy.perception.playerPos, currentTurn};
    } else if (!hasRecentMemory(enemy.memory, currentTurn)) {
        enemy.memory = {};
    }
}

Action makeDecision(Enemy& enemy, const GameState& game) {
    if (enemy.hp <= 0) return {ActionType::Wait, enemy.pos};

    const Map& map = game.map;
    const Perception& sight = enemy.perception;
    const bool recovering = enemy.state == EnemyState::Flee ||
                            enemy.state == EnemyState::Heal;

    // 逃兵血量降到三分之一时撤退，脱离视线后治疗，直到回满。
    if (enemy.type == EnemyType::Fleeing && enemy.hp < enemy.maxHp &&
        (enemy.hp <= enemy.maxHp / 3 || recovering)) {
        if (!sight.seesPlayer) {
            return chooseAction(enemy, EnemyState::Heal, ActionType::Heal, enemy.pos);
        }
        const Point safe = findSafePoint(map, enemy.pos, sight.playerPos);
        if (safe != enemy.pos && safe != sight.playerPos && isWalkable(map, safe)) {
            return moveToward(enemy, map, EnemyState::Flee, safe);
        }
        if (sight.distanceToPlayer != 1) {
            return chooseAction(enemy, EnemyState::Flee, ActionType::Wait, enemy.pos);
        }
        // 玩家已经贴近且没有撤退落点时，仍可近战自保。
    }

    if (sight.seesPlayer && sight.distanceToPlayer == 1) {
        return chooseAction(enemy, EnemyState::Attack, ActionType::Attack, sight.playerPos);
    }

    if (!sight.seesPlayer && !hasRecentMemory(enemy.memory, game.turn)) {
        return patrol(enemy, map);
    }

    // 只使用本回合感知或有时效的情报，不读取隐藏玩家的位置。
    const Point target = sight.seesPlayer ? sight.playerPos : enemy.memory.lastSeen;
    if (enemy.type == EnemyType::Guardian && getDistance(enemy.home, target) > GUARD_RADIUS) {
        return moveToward(enemy, map, EnemyState::Patrol, enemy.home);
    }
    if (enemy.type == EnemyType::Ambusher && isWalkable(map, target) &&
        (sight.seesPlayer || enemy.memory.lastSeenTurn == game.turn)) {
        Point flank = flankPoint(enemy, game, target);
        if (flank != target)
            return moveToward(enemy, map, EnemyState::Chase, flank);
    }
    if (!sight.seesPlayer)
        return moveToward(enemy, map, EnemyState::Search, searchNearby(enemy, game));
    if (enemy.type == EnemyType::Ambusher) {
        const Point ambush = findAmbushPoint(map, target);
        if (ambush != target && isWalkable(map, ambush)) {
            return moveToward(enemy, map, EnemyState::Patrol, ambush);
        }
        return chooseAction(enemy, EnemyState::Patrol, ActionType::Wait, enemy.pos);
    }
    return moveToward(enemy, map, EnemyState::Chase, target);
}

void shareInformation(std::vector<Enemy>& enemies, int currentTurn) {
    // 保存共享前的情报，避免同一回合由第二个敌人马上转发给第三个。
    std::vector<Memory> beforeSharing;
    beforeSharing.reserve(enemies.size());
    for (const Enemy& enemy : enemies) {
        beforeSharing.push_back(enemy.memory);
    }

    for (Enemy& receiver : enemies) {
        if (receiver.hp <= 0) continue;
        if (!hasRecentMemory(receiver.memory, currentTurn)) {
            receiver.memory = {};
        }
        for (std::size_t i = 0; i < enemies.size(); ++i) {
            const Enemy& sender = enemies[i];
            const Memory& info = beforeSharing[i];
            if (&sender == &receiver || sender.hp <= 0 ||
                !hasRecentMemory(info, currentTurn) ||
                info.lastSeenTurn <= receiver.memory.lastSeenTurn ||
                getDistance(sender.pos, receiver.pos) > SHARE_RANGE) {
                continue;
            }
            receiver.memory = info;
        }
    }
}
