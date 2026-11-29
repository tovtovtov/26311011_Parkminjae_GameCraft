#include "InvincibleSkill.h"
#include "Effect.h"
#include "SoundManager.h"

#include <cstdio>

InvincibleSkill::InvincibleSkill(
    EntityManager& entityManager,
    const AnimationManager& animationManager,
    float duration,
    float cooldown,
    float durationPerLevel
)
    : Skill(
        "Invincible",
        0,
        cooldown,
        0.0f
    ),
    m_entityManager(entityManager),
    m_animationManager(animationManager),
    m_duration(duration),
    m_durationPerLevel(durationPerLevel),
    m_durationTimer(0.0f)
{
}

bool InvincibleSkill::Activate(
    Character& caster,
    const std::vector<Character*>& targets
)
{
    (void)targets;

    if (!IsReady() || caster.IsDead())
        return false;

    // 피격 면역 적용 (지속시간 종료 후 자동으로 정상 피해)
    float duration = GetDuration();

    caster.SetInvincible(duration);

    m_durationTimer = duration;

    // 보호막 이펙트: 지속시간 동안 반복 재생하며 시전자를 따라다님
    Effect* effect = m_entityManager.CreateEntity<Effect>(
        m_animationManager,
        "fx_shield",
        caster.GetCenter(),
        VEC2{ 32.0f, 32.0f },
        2.0f,
        true,
        duration
    );

    effect->SetFollowTarget(&caster, VEC2{ 0.0f, 0.0f });

    // 보호막 발동음 (힐 사운드 공용)
    SoundManager::PlayEffect("heal");

    StartCooldown();

    return true;
}

void InvincibleSkill::Update(float deltaTime)
{
    Skill::Update(deltaTime);

    if (m_durationTimer > 0.0f)
    {
        m_durationTimer -= deltaTime;

        if (m_durationTimer < 0.0f)
            m_durationTimer = 0.0f;
    }
}

bool InvincibleSkill::IsRunning() const
{
    return m_durationTimer > 0.0f;
}

float InvincibleSkill::GetDurationRemaining() const
{
    return m_durationTimer;
}

float InvincibleSkill::GetDuration() const
{
    return m_duration + m_durationPerLevel * (m_level - 1);
}

std::string InvincibleSkill::GetEffectText() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "무적 %.1f초", GetDuration());

    return text;
}
