#pragma once

#include "Entity.h"
#include "Animator.h"
#include "Character.h"

#include <string>

// =================================
// 시각 효과 전용 Entity (공격 판정 없음)
// =================================

class Effect : public Entity
{
private:
    // 애니메이션 재생
    Animator m_animator;

    // 프레임 내부 기준점 (이 점이 m_position에 오도록 그림)
    VEC2 m_anchor;

    // 출력 배율
    float m_scale;

    // 반복 재생 여부
    bool m_loop;

    // 유지 시간 (0 이하면 애니메이션 종료 시 제거)
    float m_lifeTime;

    // 경과 시간
    float m_elapsedTime;

    // 따라다닐 대상 (없으면 고정 위치)
    const Character* m_followTarget;

    // 대상 몸 중심 기준 오프셋
    VEC2 m_followOffset;

private:
    // 애니메이션이 없거나 끝나지 않을 때를 대비한 최대 유지 시간
    static constexpr float MAX_LIFE_TIME = 10.0f;

public:
    Effect(
        const AnimationManager& animationManager,
        const std::string& animationName,
        const VEC2& worldPoint,
        const VEC2& anchor,
        float scale = 2.0f,
        bool loop = false,
        float lifeTime = 0.0f
    );

    // 대상 몸 중심 + offset 위치를 따라다님
    void SetFollowTarget(
        const Character* target,
        const VEC2& offset
    );

    void Update(float deltaTime) override;
    void Render() const override;

    // 이펙트는 항상 캐릭터 위에 그림
    float GetRenderDepth() const override;
};
