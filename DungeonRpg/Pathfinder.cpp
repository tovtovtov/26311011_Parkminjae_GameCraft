#include "Pathfinder.h"

#include <queue>
#include <vector>
#include <algorithm>
#include <limits>
#include <cmath>

namespace
{
    struct Node
    {
        int x;
        int y;

        int g;
        int f;
    };

    struct NodeCompare
    {
        bool operator()(const Node& a, const Node& b) const
        {
            return a.f > b.f;
        }
    };

    int Heuristic(int x1, int y1, int x2, int y2)
    {
        return std::abs(x1 - x2) + std::abs(y1 - y2);
    }
}

bool Pathfinder::FindPath(
    const MapData& groundMap,
    const MapData& wallMap,
    int startX,
    int startY,
    int goalX,
    int goalY,
    std::vector<std::pair<int, int>>& outPath
)
{
    outPath.clear();

    int width = groundMap.GetWidth();
    int height = groundMap.GetHeight();

    if (width <= 0 || height <= 0)
        return false;

    if (width != wallMap.GetWidth() ||
        height != wallMap.GetHeight())
    {
        return false;
    }

    // 시작 위치와 목적지가 이동 가능한지 확인
    if (!groundMap.IsWalkable(startX, startY, wallMap) ||
        !groundMap.IsWalkable(goalX, goalY, wallMap))
    {
        return false;
    }

    // 시작 위치와 목적지가 같은 경우
    if (startX == goalX && startY == goalY)
        return true;

    const int total = width * height;
    const int INF = (std::numeric_limits<int>::max)();

    auto ToIndex = [width](int x, int y)
        {
            return y * width + x;
        };

    std::vector<int> gScore(total, INF);
    std::vector<int> parent(total, -1);
    std::vector<bool> closed(total, false);

    std::priority_queue<
        Node,
        std::vector<Node>,
        NodeCompare
    > openList;

    int startIndex = ToIndex(startX, startY);
    int goalIndex = ToIndex(goalX, goalY);

    gScore[startIndex] = 0;

    openList.push({
        startX,
        startY,
        0,
        Heuristic(startX, startY, goalX, goalY)
        });

    // 상하좌우 4방향
    const int dx[4] = { 0, 0, -1, 1 };
    const int dy[4] = { -1, 1, 0, 0 };

    while (!openList.empty())
    {
        Node current = openList.top();
        openList.pop();

        int currentIndex = ToIndex(
            current.x,
            current.y
        );

        if (closed[currentIndex])
            continue;

        if (current.g != gScore[currentIndex])
            continue;

        closed[currentIndex] = true;

        // 목적지 도착
        if (currentIndex == goalIndex)
        {
            int index = goalIndex;

            while (index != startIndex)
            {
                if (index < 0)
                {
                    outPath.clear();
                    return false;
                }

                int x = index % width;
                int y = index / width;

                outPath.push_back({ x, y });

                index = parent[index];
            }

            std::reverse(
                outPath.begin(),
                outPath.end()
            );

            return true;
        }

        // 주변 타일 탐색
        for (int i = 0; i < 4; ++i)
        {
            int nextX = current.x + dx[i];
            int nextY = current.y + dy[i];

            if (!groundMap.IsWalkable(
                nextX,
                nextY,
                wallMap))
            {
                continue;
            }

            int nextIndex = ToIndex(nextX, nextY);

            if (closed[nextIndex])
                continue;

            int newG = current.g + 1;

            if (newG >= gScore[nextIndex])
                continue;

            gScore[nextIndex] = newG;
            parent[nextIndex] = currentIndex;

            int h = Heuristic(
                nextX,
                nextY,
                goalX,
                goalY
            );

            openList.push({
                nextX,
                nextY,
                newG,
                newG + h
                });
        }
    }

    // 목적지까지 도달할 수 없는 경우
    return false;
}