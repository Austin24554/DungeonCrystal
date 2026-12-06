#include "map.h"

#include <iostream>
#include <limits>
#include <queue>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

int main() {
    Map map = generateMap(MAP_WIDTH, MAP_HEIGHT);
    CHECK(map.width == 30 && map.height == 20 && map.tiles.size() == 20);
    for (const auto& row : map.tiles) CHECK(row.size() == 30);
    CHECK(generateMap(30, 20).tiles == map.tiles);
    CHECK(isInside(map, {0, 0}) && isInside(map, {29, 19}));
    CHECK(!isInside(map, {-1, 0}) && !isInside(map, {30, 1}));
    CHECK(!isInside(map, {1, -1}) && !isInside(map, {1, 20}));
    CHECK(!isWalkable(map, {0, 1}) && isWalkable(map, {1, 1}));
    CHECK(map.tiles[18][28] == Tile::Exit && isWalkable(map, {28, 18}));
    CHECK(!isWalkable(map, {15, 3}) && isWalkable(map, {15, 5}));
    CHECK(getDistance({2, 3}, {5, 7}) == 7);
    CHECK(getDistance({5, 7}, {2, 3}) == 7 && getDistance({-2, -3}, {-2, -3}) == 0);
    CHECK(getDistance({std::numeric_limits<int>::min(), 0},
                      {std::numeric_limits<int>::max(), 0}) == std::numeric_limits<int>::max());
    for (Point size : {Point{0, 20}, Point{30, 0}, Point{-1, 5}, Point{2, 2}}) {
        Map invalid = generateMap(size.x, size.y);
        CHECK(invalid.width == 0 && invalid.height == 0 && invalid.tiles.empty());
        CHECK(!isInside(invalid, {0, 0}) && !isWalkable(invalid, {0, 0}));
    }
    Map small = generateMap(3, 3);
    CHECK(small.tiles[1][1] == Tile::Exit);
    Map malformed = map;
    malformed.tiles[2].pop_back();
    CHECK(!isInside(malformed, {1, 1}) && !isWalkable(malformed, {29, 2}));
    malformed = map;
    malformed.tiles.pop_back();
    CHECK(!isInside(malformed, {0, 0}));
    // 仅在测试中 flood fill 验证固定地图连通，不是提供给游戏的 BFS 寻路。
    bool seen[MAP_HEIGHT][MAP_WIDTH] = {};
    std::queue<Point> pending;
    pending.push({1, 1});
    seen[1][1] = true;
    while (!pending.empty()) {
        Point p = pending.front();
        pending.pop();
        for (Point d : {Point{1, 0}, Point{-1, 0}, Point{0, 1}, Point{0, -1}}) {
            Point next{p.x + d.x, p.y + d.y};
            if (isWalkable(map, next) && !seen[next.y][next.x]) {
                seen[next.y][next.x] = true;
                pending.push(next);
            }
        }
    }
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < map.width; ++x)
            if (isWalkable(map, {x, y})) CHECK(seen[y][x]);
    std::cout << "PASS map foundation (pathfinding/LOS/safe-point acceptance pending).\n";
}
