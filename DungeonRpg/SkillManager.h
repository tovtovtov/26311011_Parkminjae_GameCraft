#pragma once

#include "Skill.h"

#include <vector>
#include <memory>

class SkillManager
{
private:
    std::vector<std::unique_ptr<Skill>> m_skills;

public:
    void AddSkill(std::unique_ptr<Skill> skill);

    bool UseSkill(
        size_t index,
        const Character& caster,
        const std::vector<Character*>& targets
    );

    void Update(float deltaTime);

    bool IsSkillReady(size_t index) const;
};