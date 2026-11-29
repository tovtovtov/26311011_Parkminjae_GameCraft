#include "Effect.h"

Effect::Effect(
    const AnimationManager& animationManager,
    const std::string& animationName,
    const VEC2& worldPoint,
    const VEC2& anchor,
    float scale,
    bool loop,
    float lifeTime
)
    : Entity(worldPoint),
    m_animator(animationManager),
    m_anchor(anchor),
    m_scale(scale),
    m_loop(loop),
    m_lifeTime(lifeTime),
    m_elapsedTime(0.0f),
    m_followTarget(nullptr),
    m_followOffset{ 0.0f, 0.0f }
{
    m_animator.Play(animationName, loop);
}

void Effect::SetFollowTarget(
    const Character* target,
    const VEC2& offset
)
{
    m_followTarget = target;
    m_followOffset = offset;

    if (m_followTarget != nullptr)
    {
        VEC2 center = m_followTarget->GetCenter();

        m_position = VEC2{
            center.x + m_followOffset.x,
            center.y + m_followOffset.y
        };
    }
}

void Effect::Update(float deltaTime)
{
    m_elapsedTime += deltaTime;

    // 따라다니는 대상이 사망하면 함께 제거
    if (m_followTarget != nullptr)
    {
        if (m_followTarget->IsDead())
        {
            SetActive(false);
            return;
        }

        VEC2 center = m_followTarget->GetCenter();

        m_position = VEC2{
            center.x + m_followOffset.x,
            center.y + m_followOffset.y
        };
    }

    m_animator.Update(deltaTime);

    bool expired = false;

    if (m_lifeTime > 0.0f)
        expired = (m_elapsedTime >= m_lifeTime);
    else
        expired = m_animator.IsFinished();

    if (expired || m_elapsedTime >= MAX_LIFE_TIME)
    {
        SetActive(false);
    }
}

void Effect::Render() const
{
    VEC2 drawPosition{
        m_position.x - m_anchor.x * m_scale,
        m_position.y - m_anchor.y * m_scale
    };

    VEC2 scale{ m_scale, m_scale };

    m_animator.Render(drawPosition, scale);
}

float Effect::GetRenderDepth() const
{
    return 1.0e9f;
}
