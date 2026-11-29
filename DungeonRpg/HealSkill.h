#pragma once

#include "Skill.h"
#include "EntityManager.h"
#include "AnimationManager.h"

// =================================
// 힐: 체력 즉시 회복 (최대 체력 초과 방지는 Character::Heal에서 처리)
// =================================

class HealSkill : public Skill
{
private:
    // 이펙트 생성용
    EntityManager& m_entityManager;
    const AnimationManager& m_animationManager;

    // 1레벨 회복량 / 레벨당 증가량
    int m_healAmount;
    int m_healPerLevel;

public:
    HealSkill(
        EntityManager& entityManager,
        const AnimationManager& animationManager,
        int healAmount,
        float cooldown,
        int healPerLevel = 10
    );

    bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) override;

    // 현재 레벨의 회복량
    int GetHealAmount() const;

    std::string GetEffectText() const override;
};
