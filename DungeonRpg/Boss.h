#pragma once

#include "Character.h"
#include "Animator.h"
#include "Pathfinder.h"

#include <string>
#include <vector>
#include <utility>

class Player;
class CollisionManager;

// =================================
// 보스 (Demon Sword)
// - 스폰 후 플레이어 위치와 상관없이 계속 추적 (run1)
// - 근거리: 콤보 공격 (주변 원형 범위, 3회 타격)
// - 중거리 + 같은 높이: 대시 공격 (직선 돌진 베기 + 도착 지점 베기)
// - 체력 50% 이하: 2페이즈 (경직 후 이동 / 공격 속도 증가, 쿨타임 감소)
// - 사망: 사망 애니메이션 후 마지막 프레임 유지
// 스프라이트는 오른쪽 / 왼쪽 시트 (128x64 프레임, 행 = 동작)
// =================================

class Boss : public Character
{
public:
    // 보스 상태 (enum class: 이름이 BossState::로 구분되는 열거형)
    enum class BossState
    {
        SPAWN,      // 등장 대기
        CHASE,      // 추적
        COMBO,      // 콤보 공격
        DASH,       // 대시 공격
        HIT,        // 페이즈 전환 경직
        DEAD        // 사망
    };

private:
    // 추적 / 공격 대상
    Player& m_player;

    // 길찾기용 바닥 / 막힘 맵, 대시 경로 충돌 확인
    const MapData& m_groundMap;
    const MapData& m_blockMap;
    const CollisionManager& m_collisionManager;

    // 애니메이션 재생 (오른쪽 / 왼쪽 시트)
    Animator m_animator;

    // 현재 상태 / 상태 유지 시간 (등장, 경직)
    BossState m_state;
    float m_stateTimer;

    // 2페이즈 여부
    bool m_isPhaseTwo;

    // A* 경로
    std::vector<std::pair<int, int>> m_path;
    size_t m_pathIndex;
    float m_repathTimer;

    // 공격 쿨타임
    float m_comboCooldownTimer;
    float m_dashCooldownTimer;

    // 이번 공격에서 이미 적용한 타격 프레임 (비트)
    unsigned int m_appliedHits;

    // 대시 시작 시 발 위치 (대시 중 출력 기준)
    VEC2 m_dashStartFoot;

    // 대시 방향 (1: 오른쪽, -1: 왼쪽)
    float m_dashDirection;

    // 피격 깜빡임
    float m_hitFlashTimer;

    // 사망 후 경험치 지급 여부
    bool m_rewardGiven;

private:
    // 애니메이션 재생 (방향에 맞는 시트 선택)
    void PlayAnimation(const std::string& action, bool loop);

    // 플레이어 쪽을 바라보도록 좌우 방향 설정
    void FacePlayer();

    // 플레이어와의 거리 (몸 중심, 픽셀)
    float GetPlayerDistance() const;

    // 현재 단계 배율
    float GetSpeedMultiplier() const;
    float GetCooldownMultiplier() const;
    float GetDamageMultiplier() const;

    // 상태별 처리
    void UpdateChase(float deltaTime);
    void UpdateCombo(float deltaTime);
    void UpdateDash(float deltaTime);

    // 공격 시작
    void StartCombo();
    void StartDash();

    // 대시 경로가 막혀 있지 않은지
    bool CanDashTo(float direction) const;

    // 경로 탐색 / 이동
    std::pair<int, int> GetFootTile() const;
    bool SetPathTo(int tileX, int tileY);
    void FollowPath(float deltaTime);

    // 원형 범위 피해
    void HitCircle(const VEC2& center, float radius, int damage);

    // 프레임 타격 (한 공격에서 프레임마다 한 번)
    bool TryHitFrame(int frame);

public:
    // footPosition: 스폰할 발 위치 (월드 좌표)
    Boss(
        const VEC2& footPosition,
        Player& player,
        const MapData& groundMap,
        const MapData& blockMap,
        const CollisionManager& collisionManager,
        const AnimationManager& animationManager,
        int maxHealth = 1500,
        float moveSpeed = 95.0f
    );

    // 피해 처리 (페이즈 전환 / 사망)
    void TakeDamage(int damage) override;

    void Update(float deltaTime) override;
    void Render() const override;

    // 현재 상태 / 2페이즈 여부 (UI 표시용)
    BossState GetBossState() const;
    bool IsPhaseTwo() const;
};
