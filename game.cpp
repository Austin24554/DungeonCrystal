#include "game.h"
#include "ai.h"
#include "map.h"

#include <algorithm>

namespace {
auto findEnemy(GameState& game, int id) {
    return std::find_if(game.enemies.begin(), game.enemies.end(),
                        [id](const Enemy& enemy) { return enemy.id == id; });
}

bool hasLivingEnemy(const GameState& game, Point pos) {
    return std::any_of(game.enemies.begin(), game.enemies.end(),
                       [pos](const Enemy& enemy) {
                           return enemy.hp > 0 && enemy.pos == pos;
                       });
}
}

GameState createGame() {
    GameState game;
    game.map = generateMap(MAP_WIDTH, MAP_HEIGHT);
    game.player.pos = {1, 1};
    Enemy enemy;
    enemy.id = 42; // 故意与 vector 下标不同，不能把 id 当下标。
    enemy.pos = {6, 3};
    enemy.home = enemy.pos;
    enemy.goal = enemy.pos;
    game.enemies.push_back(enemy);
    game.items = {{{4, 1}, ItemType::Crystal, false},
                  {{10, 8}, ItemType::Crystal, false},
                  {{24, 15}, ItemType::Crystal, false}};
    addLog(game, "Foundation: AI, pathfinding, combat and collection are TODO.");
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
    auto enemy = findEnemy(game, enemyId);
    if (game.result != GameResult::Running || enemy == game.enemies.end() ||
        enemy->hp <= 0 || !isWalkable(game.map, enemy->pos) ||
        getDistance(enemy->pos, target) != 1 || !isWalkable(game.map, target) ||
        target == game.player.pos || hasLivingEnemy(game, target)) return false;
    enemy->pos = target;
    return true;
}

void playerAttack(GameState& game) {
    // STUB(C)：尚未决定多目标/距离/冷却；本轮不扣血。
    addLog(game, "TODO: player attack is not implemented.");
}

void executeAction(GameState& game, int enemyId, const Action& action) {
    auto enemy = findEnemy(game, enemyId);
    if (enemy == game.enemies.end() || enemy->hp <= 0 ||
        game.result != GameResult::Running) return;
    switch (action.type) {
    case ActionType::Wait:
        break;
    case ActionType::Move:
        // C 拥有实际路径和坐标写权限；即使目标很远，也最多执行一步。
        enemy->path = findPath(game.map, enemy->pos, action.target);
        if (!enemy->path.empty() && moveEnemy(game, enemyId, enemy->path.front()))
            enemy->path.erase(enemy->path.begin());
        break;
    case ActionType::Attack:
    case ActionType::Heal:
        // STUB(C)：目标协议和效果待定。
        addLog(game, "TODO: enemy attack/heal is not implemented.");
        break;
    }
}

void collectItems(GameState&) {
    // STUB(C)：可显示晶石，但本轮走上去不会收集。
}

GameResult checkGameResult(const GameState& game) {
    // STUB(C)：只保留已有结果；HP/晶石/出口胜负规则待实现。
    return game.result;
}

void addLog(GameState& game, const std::string& message) {
    // 实施默认：目前不截断日志；显示层仅显示最近三条。
    game.logs.push_back(message);
}

void updateGame(GameState& game, Command command) {
    if (game.result != GameResult::Running) return;
    if (command == Command::Quit) {
        game.result = GameResult::Quit;
        return;
    }
    if (command == Command::None) return;
    Point target = game.player.pos;
    switch (command) {
    case Command::Up: --target.y; break;
    case Command::Down: ++target.y; break;
    case Command::Left: --target.x; break;
    case Command::Right: ++target.x; break;
    case Command::Attack: playerAttack(game); break;
    case Command::Wait: break;
    default: return;
    }
    if (command == Command::Up || command == Command::Down ||
        command == Command::Left || command == Command::Right) {
        if (!movePlayer(game, target)) addLog(game, "Blocked.");
    }
    // 实施默认：撞墙和未实现的 F 也耗一回合；None/Quit 不耗回合。
    ++game.turn;
    // 最小调用位置：此时所有敌人只返回 Wait，尚未接入完整感知记忆链。
    for (auto& enemy : game.enemies) {
        if (enemy.hp > 0) executeAction(game, enemy.id, makeDecision(enemy, game));
    }
    // TODO(C)：按 README 的后续时序接入感知、共享、拾取和胜负。
}
