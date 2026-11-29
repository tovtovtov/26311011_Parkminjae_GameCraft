
#pragma once

#include "Character.h"
#include "InputManager.h"
#include "Animator.h"
#include <string>

class Player : public Character
{
private:
    InputManager& m_inputManager;
    Animator m_animator;

    bool m_isAttacking;

public:
    Player(
        InputManager& inputManager,
        const AnimationManager& animationManager
    );

    void Update(float deltaTime) override;
    void Render() const override;
};
