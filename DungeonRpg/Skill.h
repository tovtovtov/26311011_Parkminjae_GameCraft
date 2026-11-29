#pragma once

#include "Character.h"

#include <string>
#include <vector>

// =================================
// 스킬의 추상 기반 클래스
// - 쿨타임 / 레벨 / 피해량 공통 관리
// - 실제 효과는 파생 클래스의 Activate에서 구현
// =================================

class Skill
{
protected:
    // 스킬 이름
    std::string m_name;

    // 피해량 (피해가 없는 스킬은 0)
    int m_damage;

    // 1레벨 쿨타임 / 남은 쿨타임
    float m_cooldown;
    float m_cooldownTimer;

    // 사거리 (픽셀)
    float m_range;

    // 스킬 레벨 (1 ~ m_maxLevel)
    int m_level;
    int m_maxLevel;

    // 레벨당 쿨타임 감소율 (0.05 = 5%)
    float m_cooldownReductionPerLevel;

protected:
    // 레벨이 반영된 쿨타임으로 쿨타임 시작
    void StartCooldown();

public:
    Skill(
        const std::string& name,
        int damage,
        float cooldown,
        float range
    );

    virtual ~Skill() = default;

    // 스킬 발동 (caster 상태를 변경할 수 있도록 non-const)
    virtual bool Activate(
        Character& caster,
        const std::vector<Character*>& targets
    ) = 0;

    // 쿨타임 감소 (지속형 스킬은 지속시간도 감소)
    virtual void Update(float deltaTime);

    // 지속형 스킬이 발동 중인지 (무적, 강화 등)
    virtual bool IsRunning() const;

    // 지속형 스킬의 남은 지속시간
    virtual float GetDurationRemaining() const;

    // 지속형 스킬의 전체 지속시간 (지속형이 아니면 0)
    virtual float GetDuration() const;

    // 쿨타임이 끝나 사용 가능한지
    bool IsReady() const;

    // 스킬 이름
    const std::string& GetName() const;

    // 쿨타임 정보 (UI 표시용, 레벨 반영)
    float GetCooldown() const;
    float GetCooldownRemaining() const;

    // 피해량
    int GetDamage() const;
    void SetDamage(int damage);

    // =================================
    // 스킬 레벨
    // =================================

    // 현재 레벨 / 최대 레벨 / 레벨업 가능 여부
    int GetLevel() const;
    int GetMaxLevel() const;
    bool CanLevelUp() const;

    // 레벨 증가 (최대 레벨이면 false)
    virtual bool LevelUp();

    // 현재 레벨의 효과 설명 (UI 표시용)
    virtual std::string GetEffectText() const;
};