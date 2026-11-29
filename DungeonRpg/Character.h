#pragma once

#include "Entity.h"

#include <string>

class Character : public Entity
{
protected:
    // 체력
    int m_health;

    // 최대 체력
    int m_maxHealth;

    // 이동 속도
    float m_moveSpeed;

    // 바라보는 방향
    std::string m_facingDirection;

    // 사망 여부
    bool m_isDead;

public:
    Character(
        const VEC2& position,
        int maxHealth,
        float moveSpeed
    );

    virtual ~Character() = default;

    // 피해 받기
    virtual void TakeDamage(int damage);

    // 체력 회복
    virtual void Heal(int amount);

    // 체력 설정
    void SetHealth(int health);

    // 최대 체력 설정
    void SetMaxHealth(int maxHealth);

    // 이동 속도 설정
    void SetMoveSpeed(float speed);

    // 바라보는 방향 설정
    void SetFacingDirection(const std::string& direction);

    // 체력 반환
    int GetHealth() const;

    // 최대 체력 반환
    int GetMaxHealth() const;

    // 이동 속도 반환
    float GetMoveSpeed() const;

    // 바라보는 방향 반환
    const std::string& GetFacingDirection() const;

    // 사망 여부 반환
    bool IsDead() const;
};