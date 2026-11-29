#include "HealSkill.h"
#include "Effect.h"
#include "SoundManager.h"

#include <cstdio>

HealSkill::HealSkill(
    EntityManager& entityManager,
    const AnimationManager& animationManager,
    int healAmount,
    float cooldown,
    int healPerLevel
)
    : Skill(
        "Heal",
        0,
        cooldown,
        0.0f
    ),
    m_entityManager(entityManager),
    m_animationManager(animationManager),
    m_healAmount(healAmount),
    m_healPerLevel(healPerLevel)
{
}

bool HealSkill::Activate(
    Character& caster,
    const std::vector<Character*>& targets
)
{
    (void)targets;

    if (!IsReady() || caster.IsDead())
        return false;

    caster.Heal(GetHealAmount());

    SoundManager::PlayEffect("heal");

    // 회복 이펙트 (시전자를 따라다님)
    Effect* effect = m_entityManager.CreateEntity<Effect>(
        m_animationManager,
        "fx_heal",
        caster.GetCenter(),
        VEC2{ 32.0f, 32.0f },
        2.0f
    );

    effect->SetFollowTarget(&caster, VEC2{ 0.0f, 0.0f });

    StartCooldown();

    return true;
}

int HealSkill::GetHealAmount() const
{
    return m_healAmount + m_healPerLevel * (m_level - 1);
}

std::string HealSkill::GetEffectText() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "회복량 %d", GetHealAmount());

    return text;
}
