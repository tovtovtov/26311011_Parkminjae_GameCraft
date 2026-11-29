#pragma once

#include "Skill.h"
#include "EntityManager.h"
#include "AnimationManager.h"

// =================================
// 무적기: 일정 시간 피격 면역 (Character::SetInvincible 사용)
// =================================

class InvincibleSkill : public Skill
{
private:
    // 이펙트 생성용
    EntityManager& m_entityManager;
    const AnimationManager& m_animationManager;

    // 1레벨 무적 지속시간 / 레벨당 증가량
    float m_duration;
    float m_durationPerLevel;
    float m_durationTimer;

public:
    InvincibleSkill(
        EntityManager& entityManager,
        const AnimationManager& animationManager,
        float duration,
        float cooldown,
        float durationPerLevel = 0.5f
    );

    bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) override;

    void Update(float deltaTime) override;

    bool IsRunning() const override;
    float GetDurationRemaining() const override;

    // 현재 레벨의 지속시간
    float GetDuration() const override;

    std::string GetEffectText() const override;
};
