#include "Character.h"

#include <algorithm>

// 생성자
Character::Character(
    const VEC2& position,
    int maxHealth,
    float moveSpeed
)
    : Entity(position),
    m_health(maxHealth),
    m_maxHealth(maxHealth),
    m_moveSpeed(moveSpeed),
    m_facingDirection("down"),
    m_isDead(false)
{
}

// 피해 받기
void Character::TakeDamage(int damage)
{
    // 이미 사망했거나 잘못된 피해량이면 무시
    if (m_isDead || damage <= 0)
        return;

    m_health -= damage;

    // 체력 최소값 제한
    if (m_health <= 0)
    {
        m_health = 0;
        m_isDead = true;
    }
}

// 체력 회복
void Character::Heal(int amount)
{
    // 사망했거나 잘못된 회복량이면 무시
    if (m_isDead || amount <= 0)
        return;

    m_health += amount;

    // 최대 체력 초과 방지
    if (m_health > m_maxHealth)
    {
        m_health = m_maxHealth;
    }
}

// 체력 설정
void Character::SetHealth(int health)
{
    m_health = std::clamp(health, 0, m_maxHealth);

    m_isDead = (m_health <= 0);
}

// 최대 체력 설정
void Character::SetMaxHealth(int maxHealth)
{
    if (maxHealth <= 0)
        return;

    m_maxHealth = maxHealth;

    // 현재 체력이 최대 체력을 초과하지 않도록 조정
    if (m_health > m_maxHealth)
    {
        m_health = m_maxHealth;
    }

    m_isDead = (m_health <= 0);
}

// 이동 속도 설정
void Character::SetMoveSpeed(float speed)
{
    if (speed < 0.0f)
        return;

    m_moveSpeed = speed;
}

// 바라보는 방향 설정
void Character::SetFacingDirection(
    const std::string& direction
)
{
    if (direction == "up" ||
        direction == "down" ||
        direction == "left" ||
        direction == "right")
    {
        m_facingDirection = direction;
    }
}

// 체력 반환
int Character::GetHealth() const
{
    return m_health;
}

// 최대 체력 반환
int Character::GetMaxHealth() const
{
    return m_maxHealth;
}

// 이동 속도 반환
float Character::GetMoveSpeed() const
{
    return m_moveSpeed;
}

// 바라보는 방향 반환
const std::string& Character::GetFacingDirection() const
{
    return m_facingDirection;
}

// 사망 여부 반환
bool Character::IsDead() const
{
    return m_isDead;
}