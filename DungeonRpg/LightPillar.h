#pragma once

#include "Entity.h"
#include "Animator.h"
#include "EntityManager.h"
#include "Character.h"

#include <string>

// =================================
// 빛 기둥: 지연 후 낙하, 착지 프레임에 원형 범위 피해 1회
// =================================

class LightPillar : public Entity
{
private:
    // 애니메이션 재생
    Animator m_animator;

    // 피격 대상 조회용
    const EntityManager& m_entityManager;

    // 시전자 (피해 대상에서 제외)
    const Character* m_owner;

    // 재생할 애니메이션 이름
    std::string m_animationName;

    // 피해량
    int m_damage;

    // 착지 지점 기준 피해 반경
    float m_radius;

    // 낙하 전 대기 시간
    float m_delay;

    // 피해가 들어가는 애니메이션 프레임
    int m_impactFrame;

    // 출력 배율
    float m_scale;

    // 낙하 시작 후 경과 시간
    float m_activeTime;

    // 낙하 시작 여부 / 피해 적용 여부
    bool m_started;
    bool m_damageApplied;

private:
    // 범위 피해 적용
    void ApplyDamage();

public:
    // groundPoint: 기둥이 떨어지는 지점 (피해 판정 중심)
    LightPillar(
        const AnimationManager& animationManager,
        const EntityManager& entityManager,
        const Character* owner,
        const VEC2& groundPoint,
        const std::string& animationName,
        int damage,
        float radius,
        float delay,
        int impactFrame = 3,
        float scale = 1.5f
    );

    void Update(float deltaTime) override;
    void Render() const override;

    // 이펙트는 항상 캐릭터 위에 그림
    float GetRenderDepth() const override;
};
