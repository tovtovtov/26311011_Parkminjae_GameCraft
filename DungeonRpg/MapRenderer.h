#pragma once

#include "MapData.h"

// =================================
// 타일맵 레이어 하나를 타일셋 텍스처로 그림 (카메라 컬링 포함)
// =================================

class MapRenderer
{
private:
    // 그릴 레이어 (소유하지 않음)
    MapData* m_mapData = nullptr;

    // 타일셋 텍스처 번호
    int m_textureKey = -1;

    // 타일셋 이미지의 가로 / 세로 타일 수
    int m_tileColumns = 0;
    int m_tileRows = 0;

public:
    // 레이어와 타일셋 연결
    void Init(
        MapData* mapData,
        int textureKey,
        int textureWidth,
        int textureHeight
    );

    // 화면에 보이는 전체 타일 출력
    void Render();

    // 지정한 한 줄만 출력 (캐릭터와 깊이 정렬할 때 사용)
    void RenderRow(int row);

private:
    // 화면에 보이는 타일 범위 계산
    void GetVisibleRange(
        int& startX,
        int& startY,
        int& endX,
        int& endY
    ) const;

    // 타일 하나 출력
    void DrawTile(int x, int y) const;
};
