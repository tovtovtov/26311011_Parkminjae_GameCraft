#pragma once

#include "glc2d.h"

// =================================
// 게임 객체의 최상위 추상 클래스
// 플레이어, 몬스터, 이펙트, 오브젝트 모두 Entity를 상속하고
// EntityManager가 한꺼번에 갱신 / 그리기 / 제거
// =================================

class Entity
{
protected:
    // 월드 내 객체 위치
    VEC2 m_position;

    // 객체 활성화 여부
    bool m_isActive;

public:
    Entity();

    // explicit: VEC2가 Entity로 자동 변환되는 것을 막음
    explicit Entity(const VEC2& position);

    virtual ~Entity() = default;

    // 객체 업데이트
    virtual void Update(float deltaTime) = 0;

    // 객체 렌더링
    virtual void Render() const = 0;

    // 위치 설정
    void SetPosition(const VEC2& position);

    // 위치 반환
    const VEC2& GetPosition() const;

    // 활성화 여부 설정
    void SetActive(bool active);

    // 활성화 여부 반환
    bool IsActive() const;

    // 렌더링 깊이 (값이 작을수록 먼저 그림 = 뒤쪽)
    // 기본값은 위치 y, 캐릭터는 발 위치, 이펙트는 항상 위
    virtual float GetRenderDepth() const;
};