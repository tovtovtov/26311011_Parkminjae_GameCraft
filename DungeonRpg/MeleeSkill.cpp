#include "MeleeSkill.h"

#include <cmath>

MeleeSkill::MeleeSkill(
    int damage,
    float cooldown,
    float range,
    float hitWidth
)
    : Skill(
        "BasicAttack",
        damage,
        cooldown,
        range
    ),
    m_hitWidth(hitWidth)
{
}

bool MeleeSkill::Activate(
    const Character& caster,
    const std::vector<Character*>& targets
)
{
    if (!IsReady())
        return false;

    const VEC2& origin = caster.GetPosition();

    float dirX = 0.0f;
    float dirY = 0.0f;

    const std::string& direction =
        caster.GetFacingDirection();

    if (direction == "up")
        dirY = -1.0f;
    else if (direction == "down")
        dirY = 1.0f;
    else if (direction == "left")
        dirX = -1.0f;
    else if (direction == "right")
        dirX = 1.0f;

    bool hit = false;

    for (Character* target : targets)
    {
        if (target == nullptr || target->IsDead())
            continue;

        const VEC2& targetPos =
            target->GetPosition();

        float dx = targetPos.x - origin.x;
        float dy = targetPos.y - origin.y;

        float forward =
            dx * dirX + dy * dirY;

        float side =
            std::abs(dx * dirY - dy * dirX);

        if (forward < 0.0f ||
            forward > m_range ||
            side > m_hitWidth * 0.5f)
        {
            continue;
        }

        target->TakeDamage(m_damage);
        hit = true;
    }

    m_cooldownTimer = m_cooldown;

    return hit;
}