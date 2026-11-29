
#include "Animator.h"
#include "glc2d.h"
#include "Camera.h"

Animator::Animator(const AnimationManager& manager)
    : m_animationManager(manager),
    m_currentClip(nullptr),
    m_currentFrame(0),
    m_elapsedTime(0.0f),
    m_loop(true),
    m_finished(false),
    m_playSpeed(1.0f)
{
}

void Animator::Play(const std::string& name, bool loop)
{
    const AnimationClip* clip = m_animationManager.Get(name);

    if (clip == nullptr)
        return;

    // 이미 재생 중인 애니메이션이면 유지
    if (m_currentClip == clip && !m_finished)
        return;

    m_currentClip = clip;
    m_currentFrame = 0;
    m_elapsedTime = 0.0f;

    m_loop = loop;
    m_finished = false;
}

void Animator::Update(float deltaTime)
{
    if (m_currentClip == nullptr || m_finished)
        return;

    if (m_currentClip->GetFrameCount() == 0)
        return;

    m_elapsedTime += deltaTime * m_playSpeed;

    while (m_elapsedTime >=
        m_currentClip->GetFrame(m_currentFrame).GetDuration())
    {
        m_elapsedTime -=
            m_currentClip->GetFrame(m_currentFrame).GetDuration();

        m_currentFrame++;

        if (m_currentFrame >= m_currentClip->GetFrameCount())
        {
            if (m_loop)
            {
                m_currentFrame = 0;
            }
            else
            {
                // 마지막 프레임에서 정지
                m_currentFrame =
                    m_currentClip->GetFrameCount() - 1;

                m_finished = true;
                m_elapsedTime = 0.0f;

                break;
            }
        }
    }
}

void Animator::Render(
    const VEC2& position,
    const VEC2& scale,
    DWORD color) const
{
    if (m_currentClip == nullptr)
        return;

    const SpriteFrame& frame =
        m_currentClip->GetFrame(m_currentFrame);

    // 월드 좌표 -> 화면 좌표 (카메라 적용)
    VEC2 screenPosition = Camera::ToScreen(position);

    g2_Draw2D(
        m_currentClip->GetTextureKey(),
        &frame.GetSrcRect(),
        &screenPosition,
        &scale,
        nullptr,
        0.0f,
        color
    );
}

bool Animator::IsFinished() const
{
    return m_finished;
}

int Animator::GetCurrentFrame() const
{
    return m_currentFrame;
}

void Animator::SetPlaySpeed(float speed)
{
    if (speed <= 0.0f)
        return;

    m_playSpeed = speed;
}

float Animator::GetPlaySpeed() const
{
    return m_playSpeed;
}
