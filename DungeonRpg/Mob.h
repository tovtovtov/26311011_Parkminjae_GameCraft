#pragma once

#include "Character.h"
#include "Animator.h"
#include "Pathfinder.h"

#include <string>
#include <vector>
#include <utility>
#include <random>

class Player;

// =================================
// 일반 몬스터
// - 배회(PATROL) -> 플레이어 감지 시 추적(CHASE) -> 멀어지면 복귀(RETURN)
// - 공격 거리 안이면 공격(ATTACK), 지정 프레임에 피해
// - 피격 시 경직 + 넉백, 사망 시 경험치 / 처치 수 지급
// =================================

class Mob : public Character
{
public:
    // AI 상태 (enum class: 이름이 AIState::로 구분되는 열거형)
    enum class AIState
    {
        PATROL,     // 배회
        CHASE,      // 추적
        RETURN,     // 복귀
        ATTACK      // 공격
    };

private:
    // 참조 객체
    Player& m_player;

    // 길찾기용 바닥 / 막힘 맵
    const MapData& m_groundMap;
    const MapData& m_wallMap;

    // 애니메이션 재생
    Animator m_animator;

    // AI 상태
    AIState m_state;

    // 생성 위치
    VEC2 m_homePosition;

    // 배회 목적지
    std::pair<int, int> m_wanderTarget;

    // 배회 반경
    int m_wanderRadiusTiles;

    // 감지 및 추적 포기 거리
    float m_detectionRange;
    float m_loseTargetRange;

    // 애니메이션 이름 접두사
    std::string m_animationPrefix;

    // A* 경로
    std::vector<std::pair<int, int>> m_path;
    size_t m_pathIndex;

    // 경로 재탐색 시간
    float m_repathTimer;

    // 난수 생성기
    std::mt19937 m_randomEngine;

    // 사망 애니메이션 재생 여부
    bool m_deathAnimationStarted;

    // =================================
    // 공격
    // =================================

    // 공격력
    int m_attackDamage;

    // 공격 거리 (몸 중심 사이 픽셀 거리)
    float m_attackRange;

    // 공격 쿨타임
    float m_attackCooldown;
    float m_attackCooldownTimer;

    // 피해가 들어가는 공격 애니메이션 프레임
    int m_attackHitFrame;

    // 이번 공격에서 피해 적용 여부
    bool m_attackHitApplied;

    // =================================
    // 피격
    // =================================

    // 피격 경직 시간
    float m_hurtDuration;
    float m_hurtTimer;

    // 넉백 속도
    float m_knockbackSpeed;
    VEC2 m_knockbackVelocity;

    // 처치 시 플레이어가 얻는 경험치
    int m_expReward;

private:
    // 현재 위치를 타일 좌표로 변환
    std::pair<int, int> GetCurrentTile() const;

    // 두 객체 사이의 거리를 타일 단위로 계산
    float GetDistanceInTiles(
        const VEC2& position
    ) const;

    // 플레이어와의 몸 중심 거리 (픽셀)
    float GetPlayerDistance() const;

    // 목적지까지 경로 계산
    bool SetPathTo(int tileX, int tileY);

    // 무작위 배회 목적지 선택
    bool ChooseWanderTarget();

    // 현재 경로를 따라 이동
    void FollowPath(float deltaTime);

    // 이동 애니메이션 재생
    void PlayMovementAnimation(bool isMoving);

    // 플레이어 방향 바라보기
    void FacePlayer();

    // 공격 시작 / 진행
    void StartAttack();
    void UpdateAttack(float deltaTime);

    // 넉백 이동 (벽 타일이면 정지)
    void ApplyKnockback(float deltaTime);

    // 상태 전환 (경로 초기화 포함)
    void ChangeState(AIState state);

public:
    Mob(
        const VEC2& spawnPosition,
        Player& player,
        const MapData& groundMap,
        const MapData& wallMap,
        const AnimationManager& animationManager,
        int maxHealth = 30,
        float moveSpeed = 70.0f,
        float detectionRange = 6.0f,
        float loseTargetRange = 9.0f,
        int minWanderRadius = 5,
        int maxWanderRadius = 10,
        const std::string& animationPrefix = "zombie",
        int attackDamage = 5,
        float attackRange = 48.0f,
        float attackCooldown = 1.5f,
        int expReward = 5
    );

    // 피해 처리
    void TakeDamage(int damage) override;

    void Update(float deltaTime) override;
    void Render() const override;

    // 현재 AI 상태
    AIState GetAIState() const;
};
