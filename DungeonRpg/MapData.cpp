
#include "MapData.h"

#include <fstream>
#include <sstream>
#include <iostream>

bool MapData::LoadCSV(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        std::cerr << "Failed to open CSV: "
            << path << '\n';
        return false;
    }

    std::vector<std::vector<int>> newTiles;

    std::string line;

    while (std::getline(file, line))
    {
        std::stringstream stream(line);
        std::string value;

        std::vector<int> row;

        while (std::getline(stream, value, ','))
        {
            size_t start =
                value.find_first_not_of(" \t\r\n");

            size_t end =
                value.find_last_not_of(" \t\r\n");

            if (start == std::string::npos)
                continue;

            value = value.substr(
                start,
                end - start + 1
            );

            try
            {
                row.push_back(std::stoi(value));
            }
            catch (...)
            {
                std::cerr << "Invalid tile ID\n";
                return false;
            }
        }

        if (!row.empty())
            newTiles.push_back(row);
    }

    if (newTiles.empty())
        return false;

    int width = static_cast<int>(
        newTiles[0].size()
        );

    for (const auto& row : newTiles)
    {
        if (static_cast<int>(row.size()) != width)
        {
            std::cerr << "Invalid CSV row width\n";
            return false;
        }
    }

    m_tiles = std::move(newTiles);

    m_width = width;
    m_height = static_cast<int>(m_tiles.size());

    return true;
}

int MapData::GetTile(int x, int y) const
{
    if (x < 0 || y < 0 ||
        x >= m_width || y >= m_height)
    {
        return -1;
    }

    return m_tiles[y][x];
}

void MapData::Create(int width, int height, int fillTile)
{
    if (width <= 0 || height <= 0)
        return;

    m_width = width;
    m_height = height;

    m_tiles.assign(
        height,
        std::vector<int>(width, fillTile)
    );
}

void MapData::SetTile(int x, int y, int tile)
{
    if (x < 0 || y < 0 ||
        x >= m_width || y >= m_height)
    {
        return;
    }

    m_tiles[y][x] = tile;
}

int MapData::GetWidth() const
{
    return m_width;
}

int MapData::GetHeight() const
{
    return m_height;
}

int MapData::GetTileSize() const
{
    return m_tileSize;
}

bool MapData::IsWalkable(
    int x,
    int y,
    const MapData& wallMap
) const
{
    // 두 맵의 범위를 벗어나면 이동 불가
    if (x < 0 || y < 0 ||
        x >= m_width || y >= m_height)
    {
        return false;
    }

    if (x >= wallMap.GetWidth() ||
        y >= wallMap.GetHeight())
    {
        return false;
    }

    // 바닥이 없으면 이동 불가
    if (GetTile(x, y) < 0)
        return false;

    // wallMap(벽 또는 CollisionManager의 막힘 맵)에 타일이 있으면 이동 불가

    if (wallMap.GetTile(x, y) != -1)
        return false;

    return true;
}