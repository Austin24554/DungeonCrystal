#include "ai.h"
#include "map.h"

namespace {
constexpr int GUARD_RADIUS = 4;
constexpr int SHARE_RANGE = 6;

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
        return moveToward(enemy, map, EnemyState::Patrol, enemy.home);
    }

    // 看不见玩家时，只能往上次发现的位置搜索。
    const Point target = sight.seesPlayer ? sight.playerPos : enemy.memory.lastSeen;
    if (enemy.type == EnemyType::Guardian && getDistance(enemy.home, target) > GUARD_RADIUS) {
        return moveToward(enemy, map, EnemyState::Patrol, enemy.home);
    }
    if (enemy.type == EnemyType::Ambusher && sight.seesPlayer) {
        const Point ambush = findAmbushPoint(map, target);
        if (ambush != target && isWalkable(map, ambush)) {
            return moveToward(enemy, map, EnemyState::Patrol, ambush);
        }
        return chooseAction(enemy, EnemyState::Patrol, ActionType::Wait, enemy.pos);
    }
    const EnemyState state = sight.seesPlayer ? EnemyState::Chase : EnemyState::Search;
    return moveToward(enemy, map, state, target);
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
