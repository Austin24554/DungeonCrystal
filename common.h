#pragma once

#include <vector>
#include <string>

constexpr int MAP_WIDTH = 30;
constexpr int MAP_HEIGHT = 20;
constexpr int REQUIRED_CRYSTALS = 3;
constexpr int PLAYER_MAX_HP = 100;
// 玩家 4 次命中可击杀 50 血伏击者；普通敌人提高到 120 血，需要 8 次命中。
constexpr int PLAYER_ATTACK = 16;
constexpr int ENEMY_MAX_HP = 120;
// 满血可承受 4 次攻击；三瓶危险药和一瓶安全药全用上也只能承受 10 次。
constexpr int ENEMY_ATTACK = 20;
constexpr int ENEMY_VIEW_RANGE = 6;
constexpr int MEMORY_DURATION = 8;
constexpr int POTION_HEAL_AMOUNT = 30;
// 三个危险区域中的药恢复 30 点，唯一一个安全位置上的药只恢复 20 点。
constexpr int SAFE_POTION_HEAL_AMOUNT = 20;

struct Point {
    int x = 0;
    int y = 0;
    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
    bool operator!=(const Point& other) const { return !(*this == other); }
};

// 路径不含起点、包含终点；同点、无路、非法输入均返回空。
using Path = std::vector<Point>;

enum class Tile { Floor = 0, Wall = 1, Exit = 2 };
enum class EnemyType { Hunter, Guardian, Ambusher, Fleeing };
enum class EnemyState { Patrol, Chase, Search, Attack, Flee, Heal };
enum class ItemType { Crystal, Heal, Speed, Invisibility };
enum class ActionType { Wait, Move, Attack, Heal };
enum class Command { None, Up, Down, Left, Right, Attack, Wait, Quit, NewMap };
enum class GameResult { Running, Won, Lost, Quit };

struct Map {
    int width = 0;
    int height = 0;
    std::vector<std::vector<Tile>> tiles;
};

struct Player {
    Point pos;
    int hp = PLAYER_MAX_HP;
    int maxHp = PLAYER_MAX_HP;
    int attack = PLAYER_ATTACK;
    int crystals = 0;
    int speedTurns = 0;
    int invisibleTurns = 0;
};

struct Perception {
    bool seesPlayer = false;
    Point playerPos;
    int distanceToPlayer = -1;
};

struct Memory {
    bool hasLastSeen = false;
    Point lastSeen;
    int lastSeenTurn = -1;
};

struct Enemy {
    int id = 0;
    Point pos;
    Point home;
    int hp = ENEMY_MAX_HP;
    int maxHp = ENEMY_MAX_HP;
    int attack = ENEMY_ATTACK;
    int viewRange = ENEMY_VIEW_RANGE;
    EnemyType type = EnemyType::Hunter;
    EnemyState state = EnemyState::Patrol;
    Perception perception;
    Memory memory;
    Point goal;
    Path path;
    Point patrolEnd{-1, -1}; // 有巡逻点时，在它和 home 之间往返。
    int searchStarted = -1;
};

struct Item {
    Point pos;
    ItemType type = ItemType::Crystal;
    bool collected = false;
    int healAmount = POTION_HEAL_AMOUNT;
};

struct Action {
    ActionType type = ActionType::Wait;
    // Move：最终目标格，C 调寻路后最多执行一步，禁止瞬移。
    // Attack：敌人的攻击目标位置；当前项目仅允许攻击相邻玩家。
    // Heal：接受治疗的单位位置；当前项目仅允许敌人治疗自己。
    Point target;
};

struct GameState {
    Map map;
    Player player;
    std::vector<Enemy> enemies;
    std::vector<Item> items;
    int turn = 0;
    GameResult result = GameResult::Running;
    std::vector<std::string> logs;
};
