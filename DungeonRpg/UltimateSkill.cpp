#include "UltimateSkill.h"
#include "LightPillar.h"
#include "CombatUtil.h"

#include <cstdio>

UltimateSkill::UltimateSkill(
    EntityManager& entityManager,
    const AnimationManager& animationManager,
    int damage,
    float cooldown,
    int pillarCount,
    float firstDistance,
    float spacing,
    float radius,
    float interval,
    int damagePerLevel
)
    : Skill(
        "Ultimate",
        damage,
        cooldown,
        firstDistance + spacing * (pillarCount - 1)
    ),
    m_entityManager(entityManager),
    m_animationManager(animationManager),
    m_pillarCount(pillarCount),
    m_firstDistance(firstDistance),
    m_spacing(spacing),
    m_radius(radius),
    m_interval(interval),
    m_damagePerLevel(damagePerLevel)
{
}

bool UltimateSkill::Activate(
    Character& caster,
    const std::vector<Character*>& targets
)
{
    (void)targets;

    if (!IsReady() || caster.IsDead())
        return false;

    VEC2 direction = DirectionToVector(caster.GetFacingDirection());
    VEC2 center = caster.GetCenter();

    for (int i = 0; i < m_pillarCount; ++i)
    {
        float distance = m_firstDistance + m_spacing * i;

        VEC2 groundPoint{
            center.x + direction.x * distance,
            center.y + direction.y * distance
        };

        // 가까운 기둥부터 순서대로 낙하
        m_entityManager.CreateEntity<LightPillar>(
            m_animationManager,
            m_entityManager,
            &caster,
            groundPoint,
            "fx_pillar",
            GetPillarDamage(),
            m_radius,
            m_interval * i
        );
    }

    StartCooldown();

    return true;
}

int UltimateSkill::GetPillarDamage() const
{
    return m_damage + m_damagePerLevel * (m_level - 1);
}

std::string UltimateSkill::GetEffectText() const
{
    char text[64];
    std::snprintf(
        text, sizeof(text),
        "피해 %d x %d", GetPillarDamage(), m_pillarCount
    );

    return text;
}
