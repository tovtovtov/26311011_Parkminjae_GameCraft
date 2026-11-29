#include "EnhanceSkill.h"
#include "Effect.h"
#include "SwordWave.h"
#include "CombatUtil.h"

#include <cstdio>

EnhanceSkill::EnhanceSkill(
    EntityManager& entityManager,
    const AnimationManager& animationManager,
    float duration,
    float cooldown,
    float damageMultiplier,
    float rangeMultiplier,
    int waveDamage,
    float waveSpeed,
    float waveDistance,
    float waveHitRadius,
    float attackSpeedMultiplier,
    float waveScale,
    float effectScale,
    float durationPerLevel
)
    : Skill(
        "Enhance",
        0,
        cooldown,
        0.0f
    ),
    m_entityManager(entityManager),
    m_animationManager(animationManager),
    m_duration(duration),
    m_durationPerLevel(durationPerLevel),
    m_durationTimer(0.0f),
    m_damageMultiplier(damageMultiplier),
    m_rangeMultiplier(rangeMultiplier),
    m_attackSpeedMultiplier(attackSpeedMultiplier),
    m_waveDamage(waveDamage),
    m_waveSpeed(waveSpeed),
    m_waveDistance(waveDistance),
    m_waveHitRadius(waveHitRadius),
    m_waveScale(waveScale),
    m_effectScale(effectScale),
    m_slashIndex(0)
{
}

bool EnhanceSkill::Activate(
    Character& caster,
    const std::vector<Character*>& targets
)
{
    (void)targets;

    if (!IsReady() || caster.IsDead())
        return false;

    m_durationTimer = GetDuration();

    // 발동 이펙트: 검이 발밑으로 떨어짐 (SwordOfJustice 64x128)
    // 몸 중심에서 26px 아래가 발 위치
    Effect* effect = m_entityManager.CreateEntity<Effect>(
        m_animationManager,
        "fx_enhance",
        caster.GetCenter(),
        VEC2{ 32.0f, 104.0f },
        m_effectScale
    );

    effect->SetFollowTarget(&caster, VEC2{ 0.0f, 26.0f });

    StartCooldown();

    return true;
}

void EnhanceSkill::Update(float deltaTime)
{
    Skill::Update(deltaTime);

    if (m_durationTimer > 0.0f)
    {
        m_durationTimer -= deltaTime;

        if (m_durationTimer < 0.0f)
            m_durationTimer = 0.0f;
    }
}

bool EnhanceSkill::IsRunning() const
{
    return m_durationTimer > 0.0f;
}

float EnhanceSkill::GetDurationRemaining() const
{
    return m_durationTimer;
}

void EnhanceSkill::OnBasicAttack(const Character& caster)
{
    if (!IsRunning())
        return;

    static const char* SLASH_TYPES[] = { "a", "b", "c" };

    const std::string& facing = caster.GetFacingDirection();

    // 예: fx_slash_a_right
    std::string animationName =
        std::string("fx_slash_") +
        SLASH_TYPES[m_slashIndex] +
        "_" +
        facing;

    m_slashIndex = (m_slashIndex + 1) % 3;

    VEC2 direction = DirectionToVector(facing);
    VEC2 center = caster.GetCenter();

    // 몸 앞쪽에서 생성 (검기 크기에 비례)
    float spawnOffset = 20.0f * m_waveScale;

    VEC2 start{
        center.x + direction.x * spawnOffset,
        center.y + direction.y * spawnOffset
    };

    m_entityManager.CreateEntity<SwordWave>(
        m_animationManager,
        m_entityManager,
        &caster,
        start,
        direction,
        animationName,
        m_waveDamage,
        m_waveSpeed,
        m_waveDistance,
        m_waveHitRadius,
        m_waveScale
    );
}

float EnhanceSkill::GetDamageMultiplier() const
{
    return IsRunning() ? m_damageMultiplier : 1.0f;
}

float EnhanceSkill::GetRangeMultiplier() const
{
    return IsRunning() ? m_rangeMultiplier : 1.0f;
}

float EnhanceSkill::GetAttackSpeedMultiplier() const
{
    return IsRunning() ? m_attackSpeedMultiplier : 1.0f;
}

float EnhanceSkill::GetDuration() const
{
    return m_duration + m_durationPerLevel * (m_level - 1);
}

std::string EnhanceSkill::GetEffectText() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "강화 %.0f초", GetDuration());

    return text;
}
