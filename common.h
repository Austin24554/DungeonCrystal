#pragma once

#include <vector>
#include <string>

constexpr int MAP_WIDTH = 30;
constexpr int MAP_HEIGHT = 20;
constexpr int REQUIRED_CRYSTALS = 3;
constexpr int PLAYER_MAX_HP = 100;
// 100 血的普通敌人需 13 次命中；三瓶治疗全用上，正面换血也只能击杀一个并剩 10 血。
constexpr int PLAYER_ATTACK = 8;
constexpr int ENEMY_MAX_HP = 100;
// 敌人只在偶数回合移动，单次攻击提高到 15，避免正面硬拼仍然代价过低。
constexpr int ENEMY_ATTACK = 15;
constexpr int ENEMY_VIEW_RANGE = 6;
constexpr int MEMORY_DURATION = 8;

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
