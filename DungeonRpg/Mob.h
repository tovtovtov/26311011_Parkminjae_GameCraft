#pragma once

#include "Character.h"
#include "Animator.h"
#include "Pathfinder.h"

#include <string>
#include <vector>
#include <utility>
#include <random>

class Player;

class Mob : public Character
{
public:
    enum class AIState
    {
        PATROL,     // 배회
        CHASE,      // 추적
        RETURN      // 복귀
    };

private:
    // 참조 객체
    Player& m_player;

    const MapData& m_groundMap;
    const MapData& m_wallMap;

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

private:
    // 현재 위치를 타일 좌표로 변환
    std::pair<int, int> GetCurrentTile() const;

    // 두 객체 사이의 거리를 타일 단위로 계산
    float GetDistanceInTiles(
        const VEC2& position
    ) const;

    // 목적지까지 경로 계산
    bool SetPathTo(int tileX, int tileY);

    // 무작위 배회 목적지 선택
    bool ChooseWanderTarget();

    // 현재 경로를 따라 이동
    void FollowPath(float deltaTime);

    // 이동 애니메이션 재생
    void PlayMovementAnimation(bool isMoving);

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
        const std::string& animationPrefix = "zombie"
    );

    // 피해 처리
    void TakeDamage(int damage) override;

    void Update(float deltaTime) override;
    void Render() const override;

    AIState GetAIState() const;
};