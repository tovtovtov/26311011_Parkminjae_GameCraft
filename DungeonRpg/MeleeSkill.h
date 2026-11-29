#pragma once

#include "Skill.h"

// =================================
// 기본 공격: 바라보는 방향 앞쪽 사각형 범위 근접 공격
// =================================

class MeleeSkill : public Skill
{
private:
    // 공격 범위 폭 (픽셀, 진행 방향의 수직 방향)
    float m_hitWidth;

    // 강화 배율 (기본 1.0)
    float m_damageMultiplier;
    float m_rangeMultiplier;

    // 공격 속도 배율 (쿨타임을 나눔)
    float m_attackSpeedMultiplier;

public:
    // damage: 피해량, range: 앞쪽 사거리, hitWidth: 공격 폭
    MeleeSkill(
        int damage,
        float cooldown,
        float range,
        float hitWidth
    );

    // 다음 공격부터 적용할 배율 설정 (강화 버프용)
    void SetModifier(
        float damageMultiplier,
        float rangeMultiplier,
        float attackSpeedMultiplier = 1.0f
    );

    // 공격 발동 (맞은 대상이 없어도 휘두르기는 성공으로 처리)
    bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) override;
};
