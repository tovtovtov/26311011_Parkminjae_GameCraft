#include "LightPillar.h"
#include "CombatUtil.h"
#include "SoundManager.h"

namespace
{
    // HeavensFury 128x128 프레임에서 기둥이 바닥에 닿는 지점
    const float ANCHOR_X = 64.0f;
    const float ANCHOR_Y = 100.0f;

    // 애니메이션이 없을 때를 대비한 최대 유지 시간
    const float MAX_ACTIVE_TIME = 5.0f;
}

LightPillar::LightPillar(
    const AnimationManager& animationManager,
    const EntityManager& entityManager,
    const Character* owner,
    const VEC2& groundPoint,
    const std::string& animationName,
    int damage,
    float radius,
    float delay,
    int impactFrame,
    float scale
)
    : Entity(groundPoint),
    m_animator(animationManager),
    m_entityManager(entityManager),
    m_owner(owner),
    m_animationName(animationName),
    m_damage(damage),
    m_radius(radius),
    m_delay(delay),
    m_impactFrame(impactFrame),
    m_scale(scale),
    m_activeTime(0.0f),
    m_started(false),
    m_damageApplied(false)
{
}

void LightPillar::ApplyDamage()
{
    auto targets = CollectTargets(m_entityManager, m_owner);

    for (Character* target : targets)
    {
        if (target == nullptr || target->IsDead())
            continue;

        VEC2 targetCenter = target->GetCenter();

        float dx = targetCenter.x - m_position.x;
        float dy = targetCenter.y - m_position.y;

        if (dx * dx + dy * dy > m_radius * m_radius)
            continue;

        target->TakeDamage(m_damage);
    }
}

void LightPillar::Update(float deltaTime)
{
    // 낙하 대기
    if (m_delay > 0.0f)
    {
        m_delay -= deltaTime;
        return;
    }

    if (!m_started)
    {
        m_started = true;
        m_animator.Play(m_animationName, false);
    }

    m_activeTime += deltaTime;

    m_animator.Update(deltaTime);

    // 착지 프레임에 한 번만 피해
    if (!m_damageApplied &&
        m_animator.GetCurrentFrame() >= m_impactFrame)
    {
        m_damageApplied = true;

        // 기둥마다 착지 순간 폭발음 (4개 -> 4번)
        SoundManager::PlayEffect("explosion");

        ApplyDamage();
    }

    if (m_animator.IsFinished() ||
        m_activeTime >= MAX_ACTIVE_TIME)
    {
        SetActive(false);
    }
}

void LightPillar::Render() const
{
    if (!m_started)
        return;

    VEC2 drawPosition{
        m_position.x - ANCHOR_X * m_scale,
        m_position.y - ANCHOR_Y * m_scale
    };

    VEC2 scale{ m_scale, m_scale };

    m_animator.Render(drawPosition, scale);
}

float LightPillar::GetRenderDepth() const
{
    return 1.0e9f;
}
