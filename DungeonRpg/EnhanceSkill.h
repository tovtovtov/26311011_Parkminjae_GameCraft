#pragma once

#include "Skill.h"
#include "EntityManager.h"
#include "AnimationManager.h"

// =================================
// 기본 공격 강화: 지속시간 동안 기본 공격 피해 / 범위 증가 + 검기 발사
// =================================

class EnhanceSkill : public Skill
{
private:
    // 이펙트 / 검기 생성용
    EntityManager& m_entityManager;
    const AnimationManager& m_animationManager;

    // 1레벨 강화 지속시간 / 레벨당 증가량
    float m_duration;
    float m_durationPerLevel;
    float m_durationTimer;

    // 기본 공격 배율
    float m_damageMultiplier;
    float m_rangeMultiplier;

    // 기본 공격 속도 배율 (애니메이션 속도 + 쿨타임)
    float m_attackSpeedMultiplier;

    // 검기 수치
    int m_waveDamage;
    float m_waveSpeed;
    float m_waveDistance;
    float m_waveHitRadius;

    // 검기 출력 배율 (기본 2.0)
    float m_waveScale;

    // 발동 이펙트 출력 배율
    float m_effectScale;

    // 검기 종류 순환 (A -> B -> C)
    int m_slashIndex;

public:
    EnhanceSkill(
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
        float attackSpeedMultiplier = 1.0f,
        float waveScale = 2.0f,
        float effectScale = 1.5f,
        float durationPerLevel = 2.0f
    );

    bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) override;

    void Update(float deltaTime) override;

    bool IsRunning() const override;
    float GetDurationRemaining() const override;

    // 기본 공격 시 호출: 강화 중이면 검기 생성
    void OnBasicAttack(const Character& caster);

    // 강화 중이면 배율, 아니면 1.0 (기본 공격에 적용)
    float GetDamageMultiplier() const;
    float GetRangeMultiplier() const;
    float GetAttackSpeedMultiplier() const;

    // 현재 레벨의 지속시간
    float GetDuration() const override;

    std::string GetEffectText() const override;
};
