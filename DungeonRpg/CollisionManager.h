#pragma once

#include "MapData.h"
#include "Character.h"
#include "EntityManager.h"

#include <vector>

// =================================
// 충돌 관리
// - 타일 단위 막힘 정보 (collision 레이어 + 장애물 타일 + 오브젝트)
// - 캐릭터 이동 시 맵 충돌 처리
// - 캐릭터 간 겹침 해소
// 막힘 정보는 MapData(-1: 통과, 1: 막힘)로 보관하므로
// 기존 Pathfinder / Mob의 wallMap 자리에 그대로 전달할 수 있음
// =================================

class CollisionManager
{
private:
    // 막힘 타일 정보 (-1: 통과, 1: 막힘)
    MapData m_blockMap;

    // 타일 한 칸 크기 (픽셀)
    int m_tileSize;

public:
    CollisionManager();

    // 막힘 정보 생성
    // collisionLayer: 벽(윗면 + 앞면)이 칠해진 레이어
    // roofLayer: 벽 윗면 레이어
    //   벽 윗면은 높이(wallHeight)만큼 아래가 실제 바닥 위치이므로
    //   윗면 타일은 통과, 윗면을 wallHeight만큼 내린 위치만 막음
    //   (캐릭터가 벽 뒤로 들어가 윗면에 가려질 수 있음)
    // propsLayer: blockingPropTiles에 포함된 타일만 막힘
    //   세로로 쌓인 장식(기둥, 석상 등)은 맨 아래 칸만 막힘
    bool Build(
        const MapData& groundLayer,
        const MapData& collisionLayer,
        const MapData& roofLayer,
        const MapData& propsLayer,
        const std::vector<int>& blockingPropTiles,
        int wallHeight = 2
    );

    // 타일 막힘 설정 (오브젝트 생성 / 제거 시)
    void SetBlocked(int tileX, int tileY, bool blocked);

    // 타일 막힘 여부 (맵 밖은 막힘)
    bool IsBlockedTile(int tileX, int tileY) const;

    // 월드 사각형이 막힌 타일과 겹치는지
    bool IsBlockedRect(
        float left,
        float top,
        float right,
        float bottom
    ) const;

    // 캐릭터를 position 위치에 놓을 수 있는지 (충돌 박스 기준)
    bool CanPlace(
        const Character& character,
        const VEC2& position
    ) const;

    // 캐릭터 이동 (x, y 축을 나눠 처리해 벽을 따라 미끄러짐)
    // 실제로 이동한 거리 반환
    VEC2 MoveCharacter(
        Character& character,
        float deltaX,
        float deltaY
    ) const;

    // 살아 있는 캐릭터끼리 겹치면 서로 밀어냄 (벽 충돌 유지)
    // 밀리지 않는 캐릭터(보스)와 겹치면 상대만 밀려남
    void ResolveCharacterOverlaps(
        const EntityManager& entityManager
    ) const;

    // Pathfinder / Mob용 막힘 맵
    const MapData& GetBlockMap() const;

    // 타일 크기 (픽셀)
    int GetTileSize() const;

    // 맵 크기 (픽셀)
    float GetWorldWidth() const;
    float GetWorldHeight() const;
};
