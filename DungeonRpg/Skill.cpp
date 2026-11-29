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
    m_range(range)
{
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