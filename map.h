#pragma once
#include "common.h"

Map generateMap(int width, int height);
bool isInside(const Map& map, Point pos);
bool isWalkable(const Map& map, Point pos);
int getDistance(Point a, Point b);
bool hasLineOfSight(const Map& map, Point from, Point to);
Path findPath(const Map& map, Point start, Point goal);
Point findSafePoint(const Map& map, Point from, Point danger);
Point findAmbushPoint(const Map& map, Point target);
