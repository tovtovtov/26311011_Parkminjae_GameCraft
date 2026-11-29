#pragma once

#include "Character.h"
#include "InputManager.h"
#include "Animator.h"
#include "SkillManager.h"
#include "EntityManager.h"
#include <string>

class MeleeSkill;
class EnhanceSkill;
class CollisionManager;

// =================================
// 플레이어
// - WASD 이동, J 기본 공격, K + 방향키 스킬
// - 피격 경직 / 피격 후 무적
// - 경험치 / 레벨 / 업그레이드 포인트 / 능력치·스킬 강화
// =================================

class Player : public Character
{
public:
    // SkillManager 등록 순서 = 스킬 번호
    enum SkillSlot
    {
        SKILL_BASIC_ATTACK = 0,     // J
        SKILL_HEAL,                 // K + S(아래)
        SKILL_INVINCIBLE,           // K + A(왼쪽)
        SKILL_ENHANCE,              // K + D(오른쪽)
        SKILL_ULTIMATE,             // K + W(위)
        SKILL_COUNT
    };

    // 업그레이드 가능한 능력치
    enum StatType
    {
        STAT_ATTACK = 0,        // 기본 공격력
        STAT_MOVE_SPEED,        // 이동 속도
        STAT_MAX_HEALTH,        // 최대 체력
        STAT_COUNT
    };

private:
    // 입력 조회
    InputManager& m_inputManager;

    // 애니메이션 재생
    Animator m_animator;

    // 공격 대상 수집 / 이펙트 생성용
    EntityManager& m_entityManager;

    // 보유 스킬 (기본 공격 포함 5개)
    SkillManager m_skillManager;

    // SkillManager가 소유한 스킬 중 Player가 직접 다루는 스킬 (소유권 없음)
    MeleeSkill* m_basicAttack;
    EnhanceSkill* m_enhanceSkill;

    // 맵 충돌 (없으면 자유 이동)
    const CollisionManager* m_collisionManager;

    // 공격 애니메이션 재생 중
    bool m_isAttacking;

    // 피격 경직 중 (hurt 애니메이션 재생 중)
    bool m_isHurt;

    // 피격 경직 최대 시간 (애니메이션이 없을 때의 안전장치)
    float m_hurtTimer;

    // 피격 후 깜빡임 남은 시간
    float m_hitFlashTimer;

    // 피격 후 자동 무적 시간
    float m_hurtInvincibleTime;

    // 다음 발소리까지 남은 시간
    float m_footstepTimer;

    // =================================
    // 성장 (경험치 / 레벨 / 업그레이드 포인트)
    // =================================

    int m_level;            // 현재 레벨
    int m_exp;              // 현재 경험치
    int m_expToNext;        // 다음 레벨까지 필요한 경험치
    int m_upgradePoints;    // 사용 가능한 강화 포인트

    // 능력치 레벨 (1 ~ 최대 레벨)
    int m_statLevels[STAT_COUNT];

    // 처치한 몬스터 수 (보스 포함)
    int m_killCount;

private:
    // 공격 애니메이션 시작 (기본 공격 / 필살기 공용)
    // playSpeed: 애니메이션 재생 속도 배율 (강화 버프 공속)
    void StartAttackAnimation(float deltaTime, float playSpeed = 1.0f);

    // 기본 공격 (강화 버프 반영)
    bool UseBasicAttack();

    // K + 방향키 스킬 사용
    bool UseSkillSlot(SkillSlot slot);

public:
    // 스킬 등록, 애니메이션 / 충돌 박스 설정
    Player(
        InputManager& inputManager,
        const AnimationManager& animationManager,
        EntityManager& entityManager
    );

    // 피해 처리 (경직 + 피격 후 무적)
    void TakeDamage(int damage) override;

    void Update(float deltaTime) override;
    void Render() const override;

    // UI용 스킬 정보 조회
    const SkillManager& GetSkillManager() const;

    // 맵 충돌 관리자 연결
    void SetCollisionManager(const CollisionManager* collisionManager);

    // =================================
    // 성장
    // =================================

    // 경험치 획득 (요구량을 넘으면 레벨업 + 포인트 지급)
    void AddExperience(int amount);

    // 레벨 / 경험치 / 요구량 / 포인트 조회
    int GetLevel() const;
    int GetExp() const;
    int GetExpToNext() const;
    int GetUpgradePoints() const;

    // 능력치 / 스킬 업그레이드 최대 레벨
    static int GetMaxUpgradeLevel();

    // 능력치 레벨 조회 / 강화 가능 여부 / 강화 (포인트 1 사용)
    int GetStatLevel(StatType stat) const;
    bool CanUpgradeStat(StatType stat) const;
    bool UpgradeStat(StatType stat);

    // 스킬 레벨 조회 / 강화 가능 여부 / 강화 (포인트 1 사용)
    int GetSkillLevel(SkillSlot slot) const;
    bool CanUpgradeSkill(SkillSlot slot) const;
    bool UpgradeSkill(SkillSlot slot);

    // 현재 기본 공격력
    int GetAttackDamage() const;

    // 처치 수 증가 / 조회 (결과 점수 계산용)
    void AddKill();
    int GetKillCount() const;

    // 테스트용: 모든 능력치 / 스킬을 최대 레벨로 올림 (필요한 만큼 레벨업)
    void CheatMaxLevel();

    // 스킬 조회 (UI 표시용)
    const Skill* GetSkill(SkillSlot slot) const;
};
