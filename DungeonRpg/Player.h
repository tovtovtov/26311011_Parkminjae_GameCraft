
#pragma once

#include "Character.h"
#include "InputManager.h"
#include "Animator.h"
#include "SkillManager.h"
#include "EntityManager.h"
#include <string>

class Player : public Character
{
private:
    InputManager& m_inputManager;
    Animator m_animator;

    EntityManager& m_entityManager;
    SkillManager m_skillManager;

    bool m_isAttacking;

public:
    Player(
        InputManager& inputManager,
        const AnimationManager& animationManager,
        EntityManager& entityManager
    );

    void Update(float deltaTime) override;
    void Render() const override;
};
