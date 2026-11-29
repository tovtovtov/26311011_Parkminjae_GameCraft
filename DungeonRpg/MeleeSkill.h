#pragma once

#include "Skill.h"

class MeleeSkill : public Skill
{
private:
    float m_hitWidth;

public:
    MeleeSkill(
        int damage,
        float cooldown,
        float range,
        float hitWidth
    );

    bool Activate(
        const Character& caster,
        const std::vector<Character*>& targets
    ) override;
};