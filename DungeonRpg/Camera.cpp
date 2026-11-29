#include "Camera.h"

#include <cmath>

Camera* Camera::s_current = nullptr;

Camera::Camera()
    : m_position{ 0.0f, 0.0f },
    m_viewWidth(1280.0f),
    m_viewHeight(720.0f),
    m_worldWidth(0.0f),
    m_worldHeight(0.0f)
{
}

void Camera::SetViewSize(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f)
        return;

    m_viewWidth = width;
    m_viewHeight = height;

    ClampToWorld();
}

void Camera::SetWorldSize(float width, float height)
{
    m_worldWidth = width;
    m_worldHeight = height;

    ClampToWorld();
}

void Camera::Follow(const VEC2& target)
{
    m_position.x = target.x - m_viewWidth * 0.5f;
    m_position.y = target.y - m_viewHeight * 0.5f;

    ClampToWorld();
}

void Camera::ClampToWorld()
{
    if (m_worldWidth > 0.0f)
    {
        float maxX = m_worldWidth - m_viewWidth;

        if (maxX < 0.0f)
            maxX = 0.0f;

        if (m_position.x < 0.0f)
            m_position.x = 0.0f;
        else if (m_position.x > maxX)
            m_position.x = maxX;
    }

    if (m_worldHeight > 0.0f)
    {
        float maxY = m_worldHeight - m_viewHeight;

        if (maxY < 0.0f)
            maxY = 0.0f;

        if (m_position.y < 0.0f)
            m_position.y = 0.0f;
        else if (m_position.y > maxY)
            m_position.y = maxY;
    }
}

const VEC2& Camera::GetPosition() const
{
    return m_position;
}

float Camera::GetViewWidth() const
{
    return m_viewWidth;
}

float Camera::GetViewHeight() const
{
    return m_viewHeight;
}

VEC2 Camera::WorldToScreen(const VEC2& world) const
{
    // ÇÈ¼¿ ´ÜÀ§·Î ¸ÂÃç Å¸ÀÏ »çÀÌ Æ´ ¹æÁö
    return VEC2{
        std::floor(world.x - m_position.x),
        std::floor(world.y - m_position.y)
    };
}

VEC2 Camera::ScreenToWorld(const VEC2& screen) const
{
    return VEC2{
        screen.x + m_position.x,
        screen.y + m_position.y
    };
}

void Camera::SetCurrent(Camera* camera)
{
    s_current = camera;
}

Camera* Camera::GetCurrent()
{
    return s_current;
}

VEC2 Camera::ToScreen(const VEC2& world)
{
    if (s_current == nullptr)
        return world;

    return s_current->WorldToScreen(world);
}
