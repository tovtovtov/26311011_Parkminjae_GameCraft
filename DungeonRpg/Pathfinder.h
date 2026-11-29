#pragma once

#include "MapData.h"

#include <vector>
#include <utility>

class Pathfinder
{
public:
    static bool FindPath(
        const MapData& groundMap,
        const MapData& wallMap,
        int startX,
        int startY,
        int goalX,
        int goalY,
        std::vector<std::pair<int, int>>& outPath
    );
};