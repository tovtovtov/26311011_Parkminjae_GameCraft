#pragma once

#include "glc2d.h"

class Entity
{
protected:
    // 월드 내 객체 위치
    VEC2 m_position;

    // 객체 활성화 여부
    bool m_isActive;

public:
    Entity();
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
};