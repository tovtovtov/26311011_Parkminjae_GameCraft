#include "MapRenderer.h"
#include "Camera.h"
#include "glc2d.h"

#include <algorithm>

void MapRenderer::Init(
    MapData* mapData,
    int textureKey,
    int textureWidth,
    int textureHeight)
{
    m_mapData = mapData;
    m_textureKey = textureKey;

    if (textureWidth <= 0 || textureHeight <= 0)
    {
        m_tileColumns = 0;
        m_tileRows = 0;
        return;
    }

    int tileSize = mapData->GetTileSize();

    m_tileColumns = textureWidth / tileSize;
    m_tileRows = textureHeight / tileSize;
}

void MapRenderer::GetVisibleRange(
    int& startX,
    int& startY,
    int& endX,
    int& endY
) const
{
    int tileSize = m_mapData->GetTileSize();

    startX = 0;
    startY = 0;
    endX = m_mapData->GetWidth() - 1;
    endY = m_mapData->GetHeight() - 1;

    Camera* camera = Camera::GetCurrent();

    if (camera == nullptr)
        return;

    // 화면에 보이는 타일 범위만 (카메라 컬링)
    const VEC2& cameraPosition = camera->GetPosition();

    int viewStartX = static_cast<int>(cameraPosition.x) / tileSize - 1;
    int viewStartY = static_cast<int>(cameraPosition.y) / tileSize - 1;

    int viewEndX = static_cast<int>(
        cameraPosition.x + camera->GetViewWidth()
        ) / tileSize + 1;

    int viewEndY = static_cast<int>(
        cameraPosition.y + camera->GetViewHeight()
        ) / tileSize + 1;

    startX = (std::max)(viewStartX, 0);
    startY = (std::max)(viewStartY, 0);
    endX = (std::min)(viewEndX, endX);
    endY = (std::min)(viewEndY, endY);
}

void MapRenderer::DrawTile(int x, int y) const
{
    int tileID = m_mapData->GetTile(x, y);

    // -1은 출력하지 않음
    if (tileID == -1)
        return;

    // Tiled 반전 플래그(상위 3비트)가 붙은 타일은 플래그 제거 후 출력
    if (tileID < -1)
        tileID &= 0x1FFFFFFF;

    // 텍스처 범위 검사
    if (tileID < 0 ||
        tileID >= m_tileColumns * m_tileRows)
        return;

    int tileSize = m_mapData->GetTileSize();

    // PNG 내부 타일 좌표
    int srcX = (tileID % m_tileColumns) * tileSize;
    int srcY = (tileID / m_tileColumns) * tileSize;

    RECT srcRect =
    {
        srcX,
        srcY,
        srcX + tileSize,
        srcY + tileSize
    };

    // 게임 월드 좌표 -> 화면 좌표
    VEC2 worldPosition =
    {
        static_cast<float>(x * tileSize),
        static_cast<float>(y * tileSize)
    };

    VEC2 position = Camera::ToScreen(worldPosition);

    VEC2 scale = { 1.0f, 1.0f };

    g2_Draw2D(
        m_textureKey,
        &srcRect,
        &position,
        &scale
    );
}

void MapRenderer::Render()
{
    if (!m_mapData || m_textureKey < 0)
        return;

    if (m_tileColumns <= 0 || m_tileRows <= 0)
        return;

    int startX, startY, endX, endY;
    GetVisibleRange(startX, startY, endX, endY);

    for (int y = startY; y <= endY; ++y)
    {
        for (int x = startX; x <= endX; ++x)
        {
            DrawTile(x, y);
        }
    }
}

void MapRenderer::RenderRow(int row)
{
    if (!m_mapData || m_textureKey < 0)
        return;

    if (m_tileColumns <= 0 || m_tileRows <= 0)
        return;

    if (row < 0 || row >= m_mapData->GetHeight())
        return;

    int startX, startY, endX, endY;
    GetVisibleRange(startX, startY, endX, endY);

    for (int x = startX; x <= endX; ++x)
    {
        DrawTile(x, row);
    }
}
