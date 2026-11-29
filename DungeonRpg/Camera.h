#pragma once

#include "glc2d.h"

// =================================
// 2D 카메라: 대상을 화면 중앙에 두고 맵 경계 안으로 제한
// 렌더링 코드(Animator, MapRenderer)는 Camera::ToScreen으로 좌표 변환
// =================================

class Camera
{
private:
    // 현재 렌더링에 사용하는 카메라 (씬이 등록 / 해제)
    static Camera* s_current;

    // 화면 좌상단의 월드 좌표
    VEC2 m_position;

    // 화면 크기
    float m_viewWidth;
    float m_viewHeight;

    // 맵(월드) 크기 (0 이하면 경계 제한 없음)
    float m_worldWidth;
    float m_worldHeight;

private:
    // 맵 경계 안으로 제한
    void ClampToWorld();

public:
    Camera();

    // 화면 크기 설정
    void SetViewSize(float width, float height);

    // 맵 크기 설정 (픽셀)
    void SetWorldSize(float width, float height);

    // 대상 위치가 화면 중앙에 오도록 이동
    void Follow(const VEC2& target);

    // 화면 좌상단 월드 좌표
    const VEC2& GetPosition() const;

    // 화면 크기
    float GetViewWidth() const;
    float GetViewHeight() const;

    // 월드 좌표 -> 화면 좌표
    VEC2 WorldToScreen(const VEC2& world) const;

    // 화면 좌표 -> 월드 좌표
    VEC2 ScreenToWorld(const VEC2& screen) const;

    // =================================
    // 현재 카메라 등록 / 조회
    // =================================

    // 렌더링에 사용할 카메라 등록 / 조회 (씬이 바뀔 때 교체)
    static void SetCurrent(Camera* camera);
    static Camera* GetCurrent();

    // 현재 카메라 기준 좌표 변환 (카메라가 없으면 그대로 반환)
    static VEC2 ToScreen(const VEC2& world);
};
