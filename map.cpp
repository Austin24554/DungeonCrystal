#include "map.h"

#include <cstdlib>
#include <limits>

namespace {
bool hasValidShape(const Map& map) {
    if (map.width <= 0 || map.height <= 0 ||
        map.tiles.size() != static_cast<std::size_t>(map.height)) return false;
    for (const auto& row : map.tiles) {
        if (row.size() != static_cast<std::size_t>(map.width)) return false;
    }
    return true;
}
}

Map generateMap(int width, int height) {
    // 实施默认：小于 3 无内部空间，返回空 Map；不尝试随机生成。
    if (width < 3 || height < 3) return {};
    Map map;
    map.width = width;
    map.height = height;
    map.tiles.assign(height, std::vector<Tile>(width, Tile::Floor));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (x == 0 || y == 0 || x == width - 1 || y == height - 1)
                map.tiles[y][x] = Tile::Wall;
        }
    }
    // 固定墙带，在 y=5 留通道；上下边缘也留通道，内部地面连通。
    if (width >= 12 && height >= 10) {
        for (int y = 2; y < height - 2; ++y) {
            if (y != 5) map.tiles[y][width / 2] = Tile::Wall;
        }
    }
    map.tiles[height - 2][width - 2] = Tile::Exit;
    return map;
}

bool isInside(const Map& map, Point pos) {
    // 非矩形/尺寸不符的地图整体视为无效，保证后续索引安全。
    return hasValidShape(map) && pos.x >= 0 && pos.y >= 0 &&
           pos.x < map.width && pos.y < map.height;
}

bool isWalkable(const Map& map, Point pos) {
    if (!isInside(map, pos)) return false;
    const Tile tile = map.tiles[pos.y][pos.x];
    return tile == Tile::Floor || tile == Tile::Exit;
}

int getDistance(Point a, Point b) {
    // 极端坐标也避免有符号溢出；超出 int 范围时饱和到 INT_MAX。
    const long long distance = std::llabs(static_cast<long long>(a.x) - b.x) +
                               std::llabs(static_cast<long long>(a.y) - b.y);
    return distance > std::numeric_limits<int>::max()
        ? std::numeric_limits<int>::max() : static_cast<int>(distance);
}

bool hasLineOfSight(const Map& map, Point from, Point to) {
    // STUB(B)：只承认同一可走格可见；这是保守占位，不是视线算法。
    return from == to && isWalkable(map, from);
}

Path findPath(const Map&, Point, Point) {
    // STUB(B)：尚未实现 BFS/A*，不能用空路径测试冒充算法验收。
    return {};
}

Point findSafePoint(const Map& map, Point from, Point) {
    // STUB(B)：合法起点原地回退；无效则返回明确哨兵 {-1,-1}。
    return isWalkable(map, from) ? from : Point{-1, -1};
}

Point findAmbushPoint(const Map& map, Point target) {
    // STUB(B)：合法目标原地回退，并不代表此处适合伏击。
    return isWalkable(map, target) ? target : Point{-1, -1};
}
