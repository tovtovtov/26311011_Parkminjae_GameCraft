#include "Entity.h"

// 기본 생성자
Entity::Entity()
    : m_position{ 0.0f, 0.0f },
    m_isActive(true)
{
}

// 위치를 지정하는 생성자
Entity::Entity(const VEC2& position)
    : m_position(position),
    m_isActive(true)
{
}

// 위치 설정
void Entity::SetPosition(const VEC2& position)
{
    m_position = position;
}

// 위치 반환
const VEC2& Entity::GetPosition() const
{
    return m_position;
}

// 활성화 여부 설정
void Entity::SetActive(bool active)
{
    m_isActive = active;
}

// 활성화 여부 반환
bool Entity::IsActive() const
{
    return m_isActive;
}

// 렌더링 깊이
float Entity::GetRenderDepth() const
{
    return m_position.y;
}
