#include "Tree.h"
#include "CollisionManager.h"

#include <cmath>

namespace
{
    // 쓰러짐 시트(208x208) 프레임 안에서 밑동 바닥 위치
    // 오른쪽으로 쓰러지는 시트는 (64, 144), 왼쪽은 좌우 반전이라 (144, 144)
    const float FALL_RIGHT_PIVOT_X = 64.0f;
    const float FALL_LEFT_PIVOT_X = 144.0f;
    const float FALL_PIVOT_Y = 144.0f;

    // 피격 흔들림
    const float SHAKE_DURATION = 0.25f;
    const float SHAKE_AMOUNT = 3.0f;

    // 종류별 정보 (TX Plant with Shadow 타일셋, 16열)
    const Tree::TreeInfo TREE_INFOS[Tree::TYPE_COUNT] =
    {
        // 큰 나무: 5x5, 밑동 (2, 4)
        { 0, 5, 5, 2, 4, 66, 79.0f, 152.0f },

        // 중간 나무: 3x5, 밑동 (1, 4)
        { 5, 3, 5, 1, 4, 70, 47.0f, 152.0f },

        // 작은 나무: 3x5, 밑동 (1, 4)
        { 9, 3, 5, 1, 4, 74, 47.0f, 150.0f }
    };
}

const Tree::TreeInfo& Tree::GetInfo(int type)
{
    if (type < 0 || type >= TYPE_COUNT)
        type = 0;

    return TREE_INFOS[type];
}

Tree::Tree(
    const AnimationManager& animationManager,
    CollisionManager& collisionManager,
    const Character& player,
    int type,
    int tileX,
    int tileY,
    int maxHealth
)
    : WorldObject(
        VEC2{ 0.0f, 0.0f },
        maxHealth
    ),
    m_animator(animationManager),
    m_collisionManager(collisionManager),
    m_player(player),
    m_type((type >= 0 && type < TYPE_COUNT) ? type : 0),
    m_trunkTileX(0),
    m_trunkTileY(0),
    m_pivot{ 0.0f, 0.0f },
    m_state(TreeState::STANDING),
    m_fallRight(true),
    m_shakeTimer(0.0f)
{
    const TreeInfo& info = GetInfo(m_type);

    int tileSize = collisionManager.GetTileSize();

    // 블록 좌상단을 위치로 사용
    m_position = VEC2{
        static_cast<float>(tileX * tileSize),
        static_cast<float>(tileY * tileSize)
    };

    m_pivot = VEC2{
        m_position.x + info.pivotX,
        m_position.y + info.pivotY
    };

    // 공격 판정 중심: 밑동 조금 위
    SetCenterOffset({ info.pivotX, info.pivotY - 24.0f });

    // 깊이 정렬 / 발 위치: 밑동 바닥
    SetCollisionBox(
        { info.pivotX, info.pivotY },
        { static_cast<float>(tileSize), static_cast<float>(tileSize) }
    );

    // 밑동 타일 이동 불가
    m_trunkTileX = tileX + info.trunkTileX;
    m_trunkTileY = tileY + info.trunkTileY;

    m_collisionManager.SetBlocked(m_trunkTileX, m_trunkTileY, true);

    m_animator.Play(GetAnimationPrefix() + "_idle", false);
}

std::string Tree::GetAnimationPrefix() const
{
    return "tree" + std::to_string(m_type + 1);
}

void Tree::TakeDamage(int damage)
{
    if (m_state != TreeState::STANDING)
        return;

    if (!CanTakeDamage() || damage <= 0)
        return;

    Character::TakeDamage(damage);

    m_shakeTimer = SHAKE_DURATION;

    if (!IsDead())
        return;

    // =================================
    // 쓰러짐 시작
    // =================================

    m_state = TreeState::FALLING;
    m_shakeTimer = 0.0f;

    // 플레이어 반대 방향으로 쓰러짐
    m_fallRight = (m_player.GetCenter().x <= m_pivot.x);

    // 밑동 충돌 제거
    m_collisionManager.SetBlocked(m_trunkTileX, m_trunkTileY, false);

    m_animator.Play(
        GetAnimationPrefix() +
        (m_fallRight ? "_fall_right" : "_fall_left"),
        false
    );
}

void Tree::Update(float deltaTime)
{
    if (m_shakeTimer > 0.0f)
        m_shakeTimer -= deltaTime;

    if (m_state == TreeState::FALLING)
    {
        m_animator.Update(deltaTime);

        // 쓰러짐 연출이 끝나면 제거
        if (m_animator.IsFinished())
        {
            SetActive(false);
        }
    }
}

void Tree::Render() const
{
    float pivotX = (m_state == TreeState::FALLING && !m_fallRight)
        ? FALL_LEFT_PIVOT_X
        : FALL_RIGHT_PIVOT_X;

    VEC2 drawPosition{
        m_pivot.x - pivotX,
        m_pivot.y - FALL_PIVOT_Y
    };

    // 피격 시 좌우 흔들림
    if (m_shakeTimer > 0.0f)
    {
        drawPosition.x += std::sin(m_shakeTimer * 80.0f) * SHAKE_AMOUNT;
    }

    VEC2 scale{ 1.0f, 1.0f };

    m_animator.Render(drawPosition, scale);
}

float Tree::GetRenderDepth() const
{
    return m_pivot.y;
}

Tree::TreeState Tree::GetTreeState() const
{
    return m_state;
}
