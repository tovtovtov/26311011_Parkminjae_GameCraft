#pragma once

#include "Character.h"

#include <string>
#include <vector>

class Skill
{
protected:
    std::string m_name;

    int m_damage;
    float m_cooldown;
    float m_cooldownTimer;

    float m_range;

public:
    Skill(
        const std::string& name,
        int damage,
        float cooldown,
        float range
    );

    virtual ~Skill() = default;

    virtual bool Activate(
        const Character& caster,
        const std::vector<Character*>& targets
    ) = 0;

    virtual void Update(float deltaTime);

    bool IsReady() const;

    const std::string& GetName() const;
};