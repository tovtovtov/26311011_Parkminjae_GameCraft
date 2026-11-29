#pragma once

#include "Skill.h"
#include "EntityManager.h"
#include "AnimationManager.h"

// =================================
// 필살기: 바라보는 방향으로 빛 기둥을 순차 낙하
// =================================

class UltimateSkill : public Skill
{
private:
    // 빛 기둥 생성용
    EntityManager& m_entityManager;
    const AnimationManager& m_animationManager;

    // 기둥 개수
    int m_pillarCount;

    // 첫 기둥까지 거리 / 기둥 간격
    float m_firstDistance;
    float m_spacing;

    // 기둥별 피해 반경
    float m_radius;

    // 기둥 사이 낙하 시간 간격
    float m_interval;

    // 레벨당 기둥 피해 증가량
    int m_damagePerLevel;

public:
    UltimateSkill(
        EntityManager& entityManager,
        const AnimationManager& animationManager,
        int damage,
        float cooldown,
        int pillarCount = 4,
        float firstDistance = 72.0f,
        float spacing = 72.0f,
        float radius = 56.0f,
        float interval = 0.12f,
        int damagePerLevel = 15
    );

    bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) override;

    // 현재 레벨의 기둥 하나당 피해
    int GetPillarDamage() const;

    std::string GetEffectText() const override;
};
