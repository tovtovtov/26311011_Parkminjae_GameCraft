#pragma once

#include "MapData.h"

#include <vector>
#include <utility>

// =================================
// A* 길찾기 (상하좌우 4방향, 타일 단위)
// =================================

class Pathfinder
{
public:
    // 시작 타일 -> 목표 타일 경로 계산
    // wallMap: 값이 있는 타일은 이동 불가
    // outPath: 시작 다음 칸부터 목표까지의 타일 목록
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
