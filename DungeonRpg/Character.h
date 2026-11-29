#pragma once

#include "Entity.h"

#include <string>

// =================================
// 체력을 가진 객체의 공통 기반 (Player, Mob, Boss, WorldObject)
// - 체력 / 피해 / 회복 / 사망
// - 피격 면역 시간
// - 판정 기준점: 몸 중심(공격) / 발 위치(맵 충돌, 깊이 정렬)
// =================================

class Character : public Entity
{
protected:
    // 체력
    int m_health;

    // 최대 체력
    int m_maxHealth;

    // 이동 속도
    float m_moveSpeed;

    // 바라보는 방향
    std::string m_facingDirection;

    // 사망 여부
    bool m_isDead;

    // 피격 면역 남은 시간 (0 이하면 면역 아님)
    float m_invincibleTimer;

    // m_position(스프라이트 좌상단) 기준 몸 중심까지의 거리
    VEC2 m_centerOffset;

    // 맵 충돌 박스 (발 부분): m_position 기준 박스 중심 / 크기
    VEC2 m_collisionOffset;
    VEC2 m_collisionSize;

    // 다른 캐릭터와 겹칠 때 밀려나는지 여부 (고정 오브젝트는 false)
    bool m_pushable;

protected:
    // 피격 면역 등 전투 관련 타이머 갱신 (파생 클래스 Update에서 호출)
    void UpdateCombatTimers(float deltaTime);

public:
    Character(
        const VEC2& position,
        int maxHealth,
        float moveSpeed
    );

    virtual ~Character() = default;

    // 피해 받기
    virtual void TakeDamage(int damage);

    // 체력 회복
    virtual void Heal(int amount);

    // 체력 설정
    void SetHealth(int health);

    // 최대 체력 설정
    void SetMaxHealth(int maxHealth);

    // 이동 속도 설정
    void SetMoveSpeed(float speed);

    // 바라보는 방향 설정
    void SetFacingDirection(const std::string& direction);

    // 체력 반환
    int GetHealth() const;

    // 최대 체력 반환
    int GetMaxHealth() const;

    // 이동 속도 반환
    float GetMoveSpeed() const;

    // 바라보는 방향 반환
    const std::string& GetFacingDirection() const;

    // 사망 여부 반환
    bool IsDead() const;

    // =================================
    // 피격 면역
    // =================================

    // 일정 시간 피격 면역 (기존 남은 시간보다 길 때만 갱신)
    void SetInvincible(float duration);

    // 피격 면역 해제
    void ClearInvincible();

    // 피격 면역 여부
    bool IsInvincible() const;

    // 피해를 받을 수 있는 상태인지 (생존 + 면역 아님)
    bool CanTakeDamage() const;

    // =================================
    // 판정 기준점
    // =================================

    // 몸 중심 오프셋 설정
    void SetCenterOffset(const VEC2& offset);

    // 몸 중심 월드 좌표 (공격 / 거리 판정 기준)
    VEC2 GetCenter() const;

    // =================================
    // 맵 충돌
    // =================================

    // 충돌 박스 설정 (centerOffset: m_position 기준 박스 중심)
    void SetCollisionBox(const VEC2& centerOffset, const VEC2& size);

    // 발 위치 = 충돌 박스 중심 월드 좌표 (타일 / 깊이 판정 기준)
    VEC2 GetFootPosition() const;

    // 충돌 박스 중심 오프셋 / 크기
    const VEC2& GetCollisionOffset() const;
    const VEC2& GetCollisionSize() const;

    // 밀어내기 여부 설정 / 조회
    void SetPushable(bool pushable);
    bool IsPushable() const;

    // 발 위치 기준으로 앞뒤 정렬
    float GetRenderDepth() const override;
};
