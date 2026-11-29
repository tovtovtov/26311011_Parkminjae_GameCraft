#pragma once

#include "WorldObject.h"
#include "Animator.h"

#include <string>

class CollisionManager;

// =================================
// 나무: 맵의 plant 레이어 나무 타일을 대체하는 오브젝트
// - 밑동 타일 1칸은 이동 불가
// - 공격받으면 흔들리고, 체력이 0이 되면 공격 반대 방향으로 쓰러진 뒤 사라짐
// - 보상 없음 (연출용)
// =================================

class Tree : public WorldObject
{
public:
    // 나무 상태
    enum class TreeState
    {
        STANDING,   // 서 있음
        FALLING     // 쓰러지는 중
    };

    // 나무 종류별 타일 정보 (plant 타일셋 기준)
    struct TreeInfo
    {
        int topLeftTile;    // 나무 블록 좌상단 타일 번호
        int widthTiles;     // 블록 가로 타일 수
        int heightTiles;    // 블록 세로 타일 수
        int trunkTileX;     // 블록 기준 밑동 타일 x
        int trunkTileY;     // 블록 기준 밑동 타일 y
        int trunkTile;      // 밑동 타일 번호 (배치 확인용)
        float pivotX;       // 블록 좌상단 기준 밑동 바닥 픽셀 x
        float pivotY;       // 블록 좌상단 기준 밑동 바닥 픽셀 y
    };

    // 나무 종류 수
    static const int TYPE_COUNT = 3;

    // 종류별 정보 (0 ~ TYPE_COUNT - 1)
    static const TreeInfo& GetInfo(int type);

private:
    // 애니메이션 재생 (서 있음 / 쓰러짐)
    Animator m_animator;

    // 밑동 충돌 설정 / 해제
    CollisionManager& m_collisionManager;

    // 쓰러지는 방향 판단용 (플레이어)
    const Character& m_player;

    // 나무 종류 (0 ~ TYPE_COUNT - 1)
    int m_type;

    // 밑동 타일 좌표 (맵 기준)
    int m_trunkTileX;
    int m_trunkTileY;

    // 밑동 바닥 월드 좌표 (쓰러짐 회전 중심)
    VEC2 m_pivot;

    // 현재 상태
    TreeState m_state;

    // 쓰러지는 방향 (true: 오른쪽)
    bool m_fallRight;

    // 피격 흔들림 남은 시간
    float m_shakeTimer;

private:
    // 종류별 애니메이션 이름 앞부분 (tree1, tree2, tree3)
    std::string GetAnimationPrefix() const;

public:
    // tileX, tileY: 나무 블록 좌상단 타일 좌표
    Tree(
        const AnimationManager& animationManager,
        CollisionManager& collisionManager,
        const Character& player,
        int type,
        int tileX,
        int tileY,
        int maxHealth = 30
    );

    // 피해 처리 (쓰러지는 중에는 무시)
    void TakeDamage(int damage) override;

    void Update(float deltaTime) override;
    void Render() const override;

    // 밑동 바닥 기준으로 앞뒤 정렬
    float GetRenderDepth() const override;

    // 현재 상태
    TreeState GetTreeState() const;
};
