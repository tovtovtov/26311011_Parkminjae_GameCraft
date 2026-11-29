#include "SwordWave.h"
#include "CombatUtil.h"

#include <cmath>
#include <algorithm>

SwordWave::SwordWave(
    const AnimationManager& animationManager,
    const EntityManager& entityManager,
    const Character* owner,
    const VEC2& startCenter,
    const VEC2& direction,
    const std::string& animationName,
    int damage,
    float speed,
    float maxDistance,
    float hitRadius,
    float scale
)
    : Entity(startCenter),
    m_animator(animationManager),
    m_entityManager(entityManager),
    m_owner(owner),
    m_direction(direction),
    m_speed(speed),
    m_maxDistance(maxDistance),
    m_traveledDistance(0.0f),
    m_damage(damage),
    m_hitRadius(hitRadius),
    m_scale(scale)
{
    m_animator.Play(animationName, false);

    // 생성 즉시 겹친 적 판정
    CheckHit();
}

void SwordWave::CheckHit()
{
    auto targets = CollectTargets(m_entityManager, m_owner);

    for (Character* target : targets)
    {
        if (target == nullptr || target->IsDead())
            continue;

        // 이미 맞은 대상은 제외
        if (std::find(
            m_hitTargets.begin(),
            m_hitTargets.end(),
            target) != m_hitTargets.end())
        {
            continue;
        }

        VEC2 targetCenter = target->GetCenter();

        float dx = targetCenter.x - m_position.x;
        float dy = targetCenter.y - m_position.y;

        if (dx * dx + dy * dy > m_hitRadius * m_hitRadius)
            continue;

        target->TakeDamage(m_damage);

        m_hitTargets.push_back(target);
    }
}

void SwordWave::Update(float deltaTime)
{
    float moveDistance = m_speed * deltaTime;

    m_position.x += m_direction.x * moveDistance;
    m_position.y += m_direction.y * moveDistance;

    m_traveledDistance += moveDistance;

    CheckHit();

    m_animator.Update(deltaTime);

    // 최대 거리 도달 또는 애니메이션 종료 시 제거
    if (m_traveledDistance >= m_maxDistance ||
        m_animator.IsFinished())
    {
        SetActive(false);
    }
}

void SwordWave::Render() const
{
    // 64x64 프레임 중심이 m_position에 오도록 출력
    VEC2 drawPosition{
        m_position.x - 32.0f * m_scale,
        m_position.y - 32.0f * m_scale
    };

    VEC2 scale{ m_scale, m_scale };

    m_animator.Render(drawPosition, scale);
}

float SwordWave::GetRenderDepth() const
{
    return 1.0e9f;
}
