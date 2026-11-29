#pragma once

#include <string>
#include "AnimationManager.h"

// =================================
// 애니메이션 재생기: 클립을 시간에 따라 넘기며 현재 프레임을 그림
// (Entity마다 하나씩 소유)
// =================================

class Animator
{
private:
    // 클립 조회용
    const AnimationManager& m_animationManager;

    // 재생 중인 클립 (없으면 nullptr)
    const AnimationClip* m_currentClip;

    // 현재 프레임 번호 / 현재 프레임에서 흐른 시간
    int m_currentFrame;
    float m_elapsedTime;

    // 반복 재생 여부 / 1회 재생 종료 여부
    bool m_loop;
    bool m_finished;

    // 재생 속도 배율 (1.0 = 기본, 2.0 = 2배속)
    float m_playSpeed;

public:
    Animator(const AnimationManager& manager);

    // 이름으로 클립 재생 (같은 클립 재생 중이면 유지)
    void Play(const std::string& name, bool loop = true);

    // 경과 시간만큼 프레임 진행
    void Update(float deltaTime);

    // 현재 프레임 그리기 (position: 월드 좌표, 카메라 자동 적용)
    // color: 색상 / 투명도 (ARGB, 기본 흰색 = 원본 그대로)
    void Render(
        const VEC2& position,
        const VEC2& scale,
        DWORD color = 0xFFFFFFFF
    ) const;

    // 1회 재생이 끝났는지
    bool IsFinished() const;

    // 현재 재생 중인 프레임 번호
    int GetCurrentFrame() const;

    // 재생 속도 배율 설정 / 조회
    void SetPlaySpeed(float speed);
    float GetPlaySpeed() const;
};
