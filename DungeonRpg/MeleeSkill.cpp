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
    m_hitWidth(hitWidth),
    m_damageMultiplier(1.0f),
    m_rangeMultiplier(1.0f),
    m_attackSpeedMultiplier(1.0f)
{
}

void MeleeSkill::SetModifier(
    float damageMultiplier,
    float rangeMultiplier,
    float attackSpeedMultiplier
)
{
    m_damageMultiplier = (damageMultiplier > 0.0f) ? damageMultiplier : 1.0f;
    m_rangeMultiplier = (rangeMultiplier > 0.0f) ? rangeMultiplier : 1.0f;
    m_attackSpeedMultiplier = (attackSpeedMultiplier > 0.0f) ? attackSpeedMultiplier : 1.0f;
}

bool MeleeSkill::Activate(
    Character& caster,
    const std::vector<Character*>& targets
)
{
    if (!IsReady())
        return false;

    // 판정 기준: 스프라이트 좌상단이 아닌 몸 중심
    const VEC2 origin = caster.GetCenter();

    // 강화 배율 적용
    const int damage = static_cast<int>(
        m_damage * m_damageMultiplier + 0.5f
        );

    const float range = m_range * m_rangeMultiplier;
    const float hitWidth = m_hitWidth * m_rangeMultiplier;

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

    for (Character* target : targets)
    {
        if (target == nullptr || target->IsDead())
            continue;

        const VEC2 targetPos = target->GetCenter();

        float dx = targetPos.x - origin.x;
        float dy = targetPos.y - origin.y;

        // 바라보는 방향 기준 전방 거리 / 측면 거리
        float forward =
            dx * dirX + dy * dirY;

        float side =
            std::abs(dx * dirY - dy * dirX);

        // 몸이 겹친 상태(약간 뒤쪽)까지는 허용
        if (forward < -16.0f ||
            forward > range ||
            side > hitWidth * 0.5f)
        {
            continue;
        }

        target->TakeDamage(damage);
    }

    // 공격 속도 배율만큼 쿨타임 감소
    m_cooldownTimer = m_cooldown / m_attackSpeedMultiplier;

    // 휘두르기 자체는 항상 성공 (애니메이션 재생 기준)
    return true;
}
