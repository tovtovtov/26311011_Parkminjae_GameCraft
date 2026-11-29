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
    m_isDead(false),
    m_invincibleTimer(0.0f),
    m_centerOffset{ 0.0f, 0.0f },
    m_collisionOffset{ 0.0f, 0.0f },
    m_collisionSize{ 16.0f, 16.0f },
    m_pushable(true)
{
}

// 전투 타이머 갱신
void Character::UpdateCombatTimers(float deltaTime)
{
    if (m_invincibleTimer > 0.0f)
    {
        m_invincibleTimer -= deltaTime;

        if (m_invincibleTimer < 0.0f)
            m_invincibleTimer = 0.0f;
    }
}

// 피해 받기
void Character::TakeDamage(int damage)
{
    // 사망 / 피격 면역 / 잘못된 피해량이면 무시
    if (!CanTakeDamage() || damage <= 0)
        return;

    m_health -= damage;

    // 체력 최소값 보정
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

    // 현재 체력이 최대 체력을 초과하지 않도록 보정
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

// 피격 면역 설정
void Character::SetInvincible(float duration)
{
    if (duration <= 0.0f)
        return;

    // 더 긴 면역이 이미 적용 중이면 유지
    m_invincibleTimer = (std::max)(m_invincibleTimer, duration);
}

// 피격 면역 해제
void Character::ClearInvincible()
{
    m_invincibleTimer = 0.0f;
}

// 피격 면역 여부
bool Character::IsInvincible() const
{
    return m_invincibleTimer > 0.0f;
}

// 피해 가능 여부
bool Character::CanTakeDamage() const
{
    return !m_isDead && !IsInvincible();
}

// 몸 중심 오프셋 설정
void Character::SetCenterOffset(const VEC2& offset)
{
    m_centerOffset = offset;
}

// 몸 중심 월드 좌표
VEC2 Character::GetCenter() const
{
    return VEC2{
        m_position.x + m_centerOffset.x,
        m_position.y + m_centerOffset.y
    };
}

// 충돌 박스 설정
void Character::SetCollisionBox(
    const VEC2& centerOffset,
    const VEC2& size
)
{
    m_collisionOffset = centerOffset;

    if (size.x > 0.0f && size.y > 0.0f)
        m_collisionSize = size;
}

// 발 위치 (충돌 박스 중심)
VEC2 Character::GetFootPosition() const
{
    return VEC2{
        m_position.x + m_collisionOffset.x,
        m_position.y + m_collisionOffset.y
    };
}

const VEC2& Character::GetCollisionOffset() const
{
    return m_collisionOffset;
}

const VEC2& Character::GetCollisionSize() const
{
    return m_collisionSize;
}

void Character::SetPushable(bool pushable)
{
    m_pushable = pushable;
}

bool Character::IsPushable() const
{
    return m_pushable;
}

// 렌더링 깊이 = 발 위치 y
float Character::GetRenderDepth() const
{
    return m_position.y + m_collisionOffset.y;
}
