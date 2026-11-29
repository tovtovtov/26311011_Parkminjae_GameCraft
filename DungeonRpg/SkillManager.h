#pragma once

#include "Skill.h"

#include <vector>
#include <memory>

// =================================
// 스킬 목록 관리 (등록 순서 = 스킬 번호)
// =================================

class SkillManager
{
private:
    // 보유 스킬 (SkillManager가 소유)
    std::vector<std::unique_ptr<Skill>> m_skills;

public:
    // 스킬 등록 (소유권 이동)
    void AddSkill(std::unique_ptr<Skill> skill);

    // index번 스킬 사용 (쿨타임 중이면 false)
    bool UseSkill(
        size_t index,
        Character& caster,
        const std::vector<Character*>& targets
    );

    // 모든 스킬 쿨타임 / 지속시간 갱신
    void Update(float deltaTime);

    // index번 스킬 사용 가능 여부
    bool IsSkillReady(size_t index) const;

    // 등록된 스킬 조회 (UI / 디버그용)
    const Skill* GetSkill(size_t index) const;
    Skill* GetSkill(size_t index);

    // 지속형 스킬 발동 중 여부
    bool IsSkillRunning(size_t index) const;

    // 등록된 스킬 수
    size_t GetSkillCount() const;
};