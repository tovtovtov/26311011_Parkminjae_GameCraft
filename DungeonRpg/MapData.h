#pragma once

#include <string>
#include <vector>

// =================================
// 타일맵 한 레이어 (Tiled에서 내보낸 CSV)
// 타일 번호 -1은 빈 칸
// =================================

class MapData
{
private:
    // 맵 크기 (타일 수)
    int m_width = 0;
    int m_height = 0;

    // 타일 한 칸 크기 (픽셀)
    int m_tileSize = 32;

    // 타일 번호 [y][x]
    std::vector<std::vector<int>> m_tiles;

public:
    // CSV 파일 로드
    bool LoadCSV(const std::string& path);

    // 타일 번호 (범위 밖이면 -1)
    int GetTile(int x, int y) const;

    // 빈 맵 생성 (모든 타일을 fillTile로 채움)
    void Create(int width, int height, int fillTile = -1);

    // 타일 변경 (범위 밖이면 무시)
    void SetTile(int x, int y, int tile);

    // 크기 조회
    int GetWidth() const;
    int GetHeight() const;
    int GetTileSize() const;

    // 이동 가능 타일 판정 (바닥이 있고 wallMap 타일이 비어 있으면 이동 가능)
    bool IsWalkable(
        int x,
        int y,
        const MapData& wallMap
    ) const;
};
