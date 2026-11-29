#pragma once

#include "Entity.h"
#include "Animator.h"
#include "EntityManager.h"
#include "Character.h"

#include <string>
#include <vector>

// =================================
// 검기: 바라보는 방향으로 날아가며 경로상 적에게 1회씩 피해 (관통)
// =================================

class SwordWave : public Entity
{
private:
    // 애니메이션 재생
    Animator m_animator;

    // 피격 대상 조회용
    const EntityManager& m_entityManager;

    // 시전자 (피해 대상에서 제외)
    const Character* m_owner;

    // 이동 방향 (단위 벡터)
    VEC2 m_direction;

    // 이동 속도 / 최대 이동 거리 / 지금까지 이동한 거리
    float m_speed;
    float m_maxDistance;
    float m_traveledDistance;

    // 피해량
    int m_damage;

    // 몸 중심 사이 거리가 이 값 이하면 명중
    float m_hitRadius;

    // 출력 배율
    float m_scale;

    // 이미 맞은 대상 (중복 피해 방지, 비교용으로만 사용)
    std::vector<const Character*> m_hitTargets;

private:
    // 명중 판정
    void CheckHit();

public:
    // startCenter: 검기 중심 시작 위치
    SwordWave(
        const AnimationManager& animationManager,
        const EntityManager& entityManager,
        const Character* owner,
        const VEC2& startCenter,
        const VEC2& direction,
        const std::string& animationName,
        int damage,
        float speed,
        float maxDistance,
        float hitRadius,
        float scale = 2.0f
    );

    void Update(float deltaTime) override;
    void Render() const override;

    // 이펙트는 항상 캐릭터 위에 그림
    float GetRenderDepth() const override;
};
