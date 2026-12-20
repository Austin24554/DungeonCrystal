#pragma once
#include "common.h"
// 这里只写了函数声明
// 约定：x 向右，y 向下，从 0 开始；访问地图用 tiles[y][x]。
// 约定：findPath 返回的 Path 不含起点、包含终点。

// 生成一张 width x height 的地图；尺寸小于 3 时返回空 Map。
Map generateMap(int width, int height);

// 按从左到右、从上到下的顺序返回 12 个房间的中心，供放置敌人和道具。
Map generateRandomMap(unsigned seed, std::vector<Point>& rooms);

// 判断坐标是否落在地图范围内（地图必须是合法矩形）。
bool isInside(const Map& map, Point pos);

// 判断该格能不能走：Floor / Exit 可以，Wall 和越界不可以。
bool isWalkable(const Map& map, Point pos);

// 两点之间的曼哈顿距离 |dx| + |dy|，溢出时饱和到 INT_MAX。
int getDistance(Point a, Point b);

// 两点之间是否没有墙遮挡（两端都必须可走）。
bool hasLineOfSight(const Map& map, Point from, Point to);

// 从 start 到 goal 的路径；无路/同点/非法输入返回空 Path。
Path findPath(const Map& map, Point start, Point goal);

// 计算敌人的可走区域，绕开队友。包抄时额外避开玩家所在的格子。
Map enemyRoutes(const GameState& game, const Enemy& enemy, Point avoid = {-1, -1});

// 安全点：按离 danger 的距离 8、7、6、5 逐圈查找，返回第一个可走且能到达的格子；
// 找不到返回 from（起点可走时），起点不可走返回 {-1,-1}。
Point findSafePoint(const Map& map, Point from, Point danger);

// 找一个适合伏击 target 的点；没有合法点返回 {-1,-1}。
Point findAmbushPoint(const Map& map, Point target);
