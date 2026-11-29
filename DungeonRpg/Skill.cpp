#include "Skill.h"

Skill::Skill(
    const std::string& name,
    int damage,
    float cooldown,
    float range
)
    : m_name(name),
    m_damage(damage),
    m_cooldown(cooldown),
    m_cooldownTimer(0.0f),
    m_range(range),
    m_level(1),
    m_maxLevel(5),
    m_cooldownReductionPerLevel(0.05f)
{
}

void Skill::StartCooldown()
{
    m_cooldownTimer = GetCooldown();
}

void Skill::Update(float deltaTime)
{
    if (m_cooldownTimer > 0.0f)
    {
        m_cooldownTimer -= deltaTime;

        if (m_cooldownTimer < 0.0f)
            m_cooldownTimer = 0.0f;
    }
}

bool Skill::IsReady() const
{
    return m_cooldownTimer <= 0.0f;
}

const std::string& Skill::GetName() const
{
    return m_name;
}

float Skill::GetCooldown() const
{
    // 레벨이 오를수록 쿨타임 감소
    float ratio = 1.0f - m_cooldownReductionPerLevel * (m_level - 1);

    if (ratio < 0.1f)
        ratio = 0.1f;

    return m_cooldown * ratio;
}

float Skill::GetCooldownRemaining() const
{
    return m_cooldownTimer;
}

bool Skill::IsRunning() const
{
    return false;
}

float Skill::GetDurationRemaining() const
{
    return 0.0f;
}

float Skill::GetDuration() const
{
    return 0.0f;
}

int Skill::GetDamage() const
{
    return m_damage;
}

void Skill::SetDamage(int damage)
{
    if (damage < 0)
        return;

    m_damage = damage;
}

int Skill::GetLevel() const
{
    return m_level;
}

int Skill::GetMaxLevel() const
{
    return m_maxLevel;
}

bool Skill::CanLevelUp() const
{
    return m_level < m_maxLevel;
}

bool Skill::LevelUp()
{
    if (!CanLevelUp())
        return false;

    ++m_level;

    return true;
}

std::string Skill::GetEffectText() const
{
    return "";
}
