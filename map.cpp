#include "map.h"

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>

namespace {

// 方向控制，顺序为：上、右、下、左。！！！
const int DX[4] = {0, 1, 0, -1};
const int DY[4] = {-1, 0, 1, 0};

// 内部临时数组的最大长度：地图固定为 30x20（MAP_WIDTH * MAP_HEIGHT = 600）。
// 如果传入更大的 Map，相关函数会提前返回，避免数组越界。
constexpr int MAX_CELLS = MAP_WIDTH * MAP_HEIGHT;

// 检查地图是否为合法矩形：行数： height，列数等于 width。
bool hasValidShape(const Map& map) {
    if (map.width <= 0 || map.height <= 0) return false;
    if (map.tiles.size() != static_cast<std::size_t>(map.height)) return false;
    for (std::size_t y = 0; y < map.tiles.size(); ++y) {
        if (map.tiles[y].size() != static_cast<std::size_t>(map.width)) return false;
    }
    return true;
}

// 二维坐标 -> 一维编号：idx = y * width + x。
int indexOf(const Map& map, Point pos) {
    return pos.y * map.width + pos.x;
}

// 一维编号 -> 二维坐标：x = idx % width，y = idx / width。
Point pointOf(const Map& map, int index) {
    return Point{index % map.width, index / map.width};
}

// 把路径原地首尾翻转（不引入 <algorithm>，只做交换）。
void reversePath(Path& path) {
    std::size_t i = 0;
    std::size_t j = path.size();
    while (i + 1 < j) {
        const Point tmp = path[i];
        path[i] = path[j - 1];
        path[j - 1] = tmp;
        ++i;
        --j;
    }
}

}  // namespace

// --------
// 生成地图
// --------
// 标准关卡用 # 表示墙，. 表示地面。敌人和道具由 createGame 放置。
// 中央墙有两道门，北路通向补给室，南路直通伏击区。
Map generateMap(int width, int height) {
    Map map;
    if (width < 3 || height < 3) return map;

    map.width = width;
    map.height = height;
    map.tiles.assign(static_cast<std::size_t>(height),
                     std::vector<Tile>(static_cast<std::size_t>(width), Tile::Floor));
    //先生成一个框（四面围墙）
    for (int x = 0; x < width; ++x) {
        map.tiles[0][x] = Tile::Wall;
        map.tiles[height - 1][x] = Tile::Wall;
    }
    for (int y = 0; y < height; ++y) {
        map.tiles[y][0] = Tile::Wall;
        map.tiles[y][width - 1] = Tile::Wall;
    }

    if (width == 30 && height == 20) {
        static constexpr char layout[20][31] = {
            "##############################",
            "#........#.....#......#......#",
            "#........#.....#..##..#..##..#",
            "#..............#..#......#...#",
            "#..##....#.....#..#...#..#...#",
            "#..####.#####.....###.#..###.#",
            "#.....#.....#..#......#......#",
            "###...#.....#..####.#####..###",
            "#..............#....#........#",
            "#..#..#.....#..#....#...##...#",
            "#..#..####.##..#..###...##...#",
            "#..#........#..#......#......#",
            "#..####..#..#..####...####.###",
            "#.....#..#............#......#",
            "#..#.....####..#..##..#......#",
            "#..####.....#..#..#..........#",
            "#.....#..#..#..#..#...#..###.#",
            "#........#.....#......#......#",
            "#..##....#.....#..##..#......#",
            "##############################",
        };
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (layout[y][x] == '#') map.tiles[y][x] = Tile::Wall;
            }
        }
    } else if (width >= 12 && height >= 10) {
        // 其他尺寸沿用简单地图。
        const int wallX = width / 2;
        for (int y = 2; y < height - 2; ++y) {
            if (y != 5) map.tiles[y][wallX] = Tile::Wall;
        }
    }

    // 出口放在右下角往里的那一格。
    map.tiles[height - 2][width - 2] = Tile::Exit;
    return map;
}

Map generateRandomMap(unsigned seed, std::vector<Point>& rooms) {
    std::mt19937 random(seed);
    Map map{MAP_WIDTH, MAP_HEIGHT, std::vector<std::vector<Tile>>(
        MAP_HEIGHT, std::vector<Tile>(MAP_WIDTH, Tile::Wall))};
    rooms.clear();
    // 把内部 28 x 18 格分为 4 列 3 行，每块留一行一列墙，再随机挖房间。
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 4; ++col) {
            int w = 4 + random() % 3;
            int h = 3 + random() % 3;
            int left = 1 + col * 7 + random() % (7 - w);
            int top = 1 + row * 6 + random() % (6 - h);
            for (int y = top; y < top + h; ++y)
                for (int x = left; x < left + w; ++x)
                    map.tiles[y][x] = Tile::Floor;
            rooms.push_back({left + w / 2, top + h / 2});
        }
    }

    // 走廊留两格宽，敌人占住其中一格时，玩家仍可从旁边绕过。
    // 拐角也要留出空间，出口贴着右下边界，不能挖穿外墙。
    auto connect = [&](Point p, Point end) {
        bool horizontal = random() % 2 == 0;
        while (true) {
            int left = p.x == MAP_WIDTH - 2 ? p.x - 1 : p.x;
            int top = p.y == MAP_HEIGHT - 2 ? p.y - 1 : p.y;
            for (int y = top; y <= top + 1; ++y)
                for (int x = left; x <= left + 1; ++x)
                    map.tiles[y][x] = Tile::Floor;
            if (p == end) break;
            if (p.y == end.y || (horizontal && p.x != end.x))
                p.x += p.x < end.x ? 1 : -1;
            else
                p.y += p.y < end.y ? 1 : -1;
        }
    };
    // 先连通每一行，相邻两行再各开一条左路和一条右路，避免出现孤岛。
    for (int i = 0; i < 12; i += 4) {
        for (int j = i; j < i + 3; ++j) connect(rooms[j], rooms[j + 1]);
        if (i == 0) continue;
        for (int side : {0, 2}) {
            int j = i + side + random() % 2;
            connect(rooms[j - 4], rooms[j]);
        }
    }
    connect({1, 1}, rooms.front());
    const Point exit{MAP_WIDTH - 2, MAP_HEIGHT - 2};
    connect(rooms.back(), exit);
    map.tiles[exit.y][exit.x] = Tile::Exit;
    return map;
}

// 是否在地图内：先验证整张图是合法矩形，再判断坐标范围。
bool isInside(const Map& map, Point pos) {
    return hasValidShape(map) && pos.x >= 0 && pos.y >= 0 &&
           pos.x < map.width && pos.y < map.height;
}

// 是否可以走：Floor（地面）和 Exit（出口）可走，Wall 和越界不可走。
bool isWalkable(const Map& map, Point pos) {
    if (!isInside(map, pos)) return false;
    const Tile tile = map.tiles[pos.y][pos.x];
    return tile == Tile::Floor || tile == Tile::Exit;
}

// 曼哈顿距离：横向格数 + 纵向格数。做了防溢出，溢出输出max.
int getDistance(Point a, Point b) {
    const long long distance = std::llabs(static_cast<long long>(a.x) - b.x) +
                               std::llabs(static_cast<long long>(a.y) - b.y);
    return distance > std::numeric_limits<int>::max()
        ? std::numeric_limits<int>::max() : static_cast<int>(distance);
}

// 视线：用整数 Bresenham 画一条直线，逐格检查有没有墙。
// 两端都必须可走；同一点在可走时返回 true。
bool hasLineOfSight(const Map& map, Point from, Point to) {
    if (!isWalkable(map, from) || !isWalkable(map, to)) return false;

    int x0 = from.x;
    int y0 = from.y;
    const int x1 = to.x;
    const int y1 = to.y;

    const int dx = std::abs(x1 - x0);
    const int dy = -std::abs(y1 - y0);
    const int sx = (x0 < x1) ? 1 : -1;
    const int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (x0 != x1 || y0 != y1) {
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
        if (!isWalkable(map, Point{x0, y0})) return false;
    }
    return true;
}

// 寻路：BFS（广度优先搜索）。
// 返回的路径不含起点、包含终点；同点/无路/非法输入返回空 Path。
Path findPath(const Map& map, Point start, Point goal) {
    Path path;
    if (!isWalkable(map, start) || !isWalkable(map, goal)) return path;
    if (start == goal) return path;

    // 把整张地图看成一排格子，编号 0 .. width*height-1。
    const long long cellCount64 = static_cast<long long>(map.width) * map.height;
    // 下面用的临时数组长度是 MAX_CELLS；更大的地图直接返回空路径。
    if (cellCount64 > MAX_CELLS) return path;
    const int cellCount = static_cast<int>(cellCount64);

    const int startIndex = indexOf(map, start);
    const int goalIndex = indexOf(map, goal);

    // parent：每个格子是从哪个格子走过来的；-1 表示还没访问。
    // visited：是否进过队列，防止来回绕圈。
    // queue：先进先出的队列，用普通数组 + head/tail 下标模拟。
    int parent[MAX_CELLS];
    char visited[MAX_CELLS];
    int queue[MAX_CELLS];

    for (int i = 0; i < cellCount; ++i) {
        parent[i] = -1;
        visited[i] = 0;
    }

    int head = 0;   // 队头
    int tail = 0;   // 下一个空位
    visited[startIndex] = 1;
    queue[tail] = startIndex;
    ++tail;

    bool reached = false;
    while (head < tail) {
        const int current = queue[head];
        ++head;
        if (current == goalIndex) { reached = true; break; }

        const Point cur = pointOf(map, current);
        for (int d = 0; d < 4; ++d) {
            const Point next{cur.x + DX[d], cur.y + DY[d]};
            if (!isWalkable(map, next)) continue;
            const int nextIndex = indexOf(map, next);
            if (visited[nextIndex]) continue;
            visited[nextIndex] = 1;
            parent[nextIndex] = current;
            queue[tail] = nextIndex;
            ++tail;
        }
    }
    if (!reached) return path;

    // 从终点沿 parent 往回走到起点，收集到的顺序是反的，最后翻转。
    for (int at = goalIndex; at != startIndex; at = parent[at]) {
        path.push_back(pointOf(map, at));
    }
    reversePath(path);
    return path;
}

Map enemyRoutes(const GameState& game, const Enemy& enemy, Point avoid) {
    Map routes = game.map;
    for (const Enemy& other : game.enemies) {
        if (other.hp > 0 && other.id != enemy.id && isInside(routes, other.pos))
            routes.tiles[other.pos.y][other.pos.x] = Tile::Wall;
    }
    if (isInside(routes, avoid)) routes.tiles[avoid.y][avoid.x] = Tile::Wall;
    return routes;
}

// 安全点：找离 danger 距离为 8、7、6、5 格 逐圈找；
// 每圈内按 y 从小到大、同一行 x 从小到大扫描
// 找到第一个"可走且能从 from 走到"的格子就立刻返回
// 5~8 圈里都没有合适格子时返回 from
Point findSafePoint(const Map& map, Point from, Point danger) {
    if (!isWalkable(map, from)) return Point{-1, -1};
    // 临时数组按 MAP_WIDTH * MAP_HEIGHT 比它大的地图不在此函数支持范围内。
    if (map.width > MAP_WIDTH || map.height > MAP_HEIGHT) return from;

    //标记从 from 能走到的所有格子
    char reachable[MAP_HEIGHT][MAP_WIDTH];
    Point queue[MAX_CELLS];

    //把地图实际范围先全部置 0
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            reachable[y][x] = 0;
        }
    }

    int head = 0; 
    int tail = 0;
    reachable[from.y][from.x] = 1;
    queue[tail] = from;
    ++tail;

    while (head < tail) {
        const Point cur = queue[head];
        ++head;
        for (int d = 0; d < 4; ++d) {
            const Point next{cur.x + DX[d], cur.y + DY[d]};
            if (!isWalkable(map, next)) continue;
            if (reachable[next.y][next.x]) continue;
            reachable[next.y][next.x] = 1;
            queue[tail] = next;
            ++tail;
        }
    }

    // 距离 8 到 5：远的优先；每圈按固定顺序扫描
    for (int dist = 8; dist >= 5; --dist) {
        for (int y = 0; y < map.height; ++y) {
            for (int x = 0; x < map.width; ++x) {
                if (!reachable[y][x]) continue;
                if (getDistance(Point{x, y}, danger) != dist) continue;
                return Point{x, y};
            }
        }
    }
    return from;
}

// 伏击点：在 target 周围半径 3 内找能到达、从 target看不到的格
// 分数 = 10 - 距离，看不见再加 6 分；分数最高者胜
// 一个都没有时返回 target（它本身可走）；target 不可走返回 {-1,-1}
Point findAmbushPoint(const Map& map, Point target) {
    if (!isWalkable(map, target)) return Point{-1, -1};

    const int radius = 3;
    Point best = target;
    int bestScore = -1;

    for (int y = target.y - radius; y <= target.y + radius; ++y) {
        for (int x = target.x - radius; x <= target.x + radius; ++x) {
            const Point cand{x, y};
            if (cand == target) continue;
            if (!isWalkable(map, cand)) continue;

            const int dist = getDistance(cand, target);
            if (dist > radius) continue;             // 只考虑圆形范围
            if (findPath(map, target, cand).empty()) continue;  // 必须能到达

            int score = 10 - dist;
            if (!hasLineOfSight(map, target, cand)) score += 6;  // 有遮挡时+6分

            if (score > bestScore) {
                bestScore = score;
                best = cand;
            }
        }
    }
    return best;
}
