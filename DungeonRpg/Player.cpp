#include "Player.h"
#include "MeleeSkill.h"
#include "HealSkill.h"
#include "InvincibleSkill.h"
#include "EnhanceSkill.h"
#include "UltimateSkill.h"
#include "CombatUtil.h"
#include "CollisionManager.h"
#include "SoundManager.h"

#include <memory>
#include <vector>
#include <cmath>

namespace
{
    // =================================
    // 성장 수치 (임시값, 최종 점검 때 조정)
    // =================================

    // 능력치 / 스킬 최대 레벨
    const int MAX_UPGRADE_LEVEL = 5;

    // 레벨업당 업그레이드 포인트
    const int POINTS_PER_LEVEL = 1;

    // 경험치 요구량: 첫 레벨업 10, 이후 레벨마다 +5
    const int EXP_BASE = 10;
    const int EXP_INCREASE = 5;

    // 기본 능력치와 레벨당 증가량
    const int BASE_ATTACK = 10;
    const int ATTACK_PER_LEVEL = 2;

    const float BASE_MOVE_SPEED = 150.0f;
    const float MOVE_SPEED_PER_LEVEL = 10.0f;

    const int BASE_MAX_HEALTH = 100;
    const int MAX_HEALTH_PER_LEVEL = 20;
}

Player::Player(
    InputManager& inputManager,
    const AnimationManager& animationManager,
    EntityManager& entityManager
)
    : Character(
        { 640.0f, 360.0f },
        BASE_MAX_HEALTH,
        BASE_MOVE_SPEED
    ),
    m_inputManager(inputManager),
    m_animator(animationManager),
    m_entityManager(entityManager),
    m_basicAttack(nullptr),
    m_enhanceSkill(nullptr),
    m_collisionManager(nullptr),
    m_isAttacking(false),
    m_isHurt(false),
    m_hurtTimer(0.0f),
    m_hitFlashTimer(0.0f),
    m_hurtInvincibleTime(0.6f),
    m_footstepTimer(0.0f),
    m_level(1),
    m_exp(0),
    m_expToNext(EXP_BASE),
    m_upgradePoints(0),
    m_statLevels{ 1, 1, 1 },
    m_killCount(0)
{
    // 64x64 프레임을 2배로 그리므로 몸 중심은 좌상단 기준 (64, 76)
    SetCenterOffset({ 64.0f, 76.0f });

    // 맵 충돌 박스: 발 부분 (좌상단 기준 중심 (64, 94), 24 x 14)
    SetCollisionBox({ 64.0f, 94.0f }, { 24.0f, 14.0f });

    // =================================
    // 스킬 등록 (등록 순서 = SkillSlot 번호)
    // 수치는 임시값, 최종 점검 때 조정
    // =================================

    // 0. 기본 공격
    auto basicAttack = std::make_unique<MeleeSkill>(
        BASE_ATTACK,    // 피해량
        0.5f,   // 쿨타임
        80.0f,  // 사거리
        60.0f   // 공격 폭
    );
    m_basicAttack = basicAttack.get();
    m_skillManager.AddSkill(std::move(basicAttack));

    // 1. 힐
    m_skillManager.AddSkill(
        std::make_unique<HealSkill>(
            m_entityManager,
            animationManager,
            30,     // 회복량
            8.0f    // 쿨타임
        )
    );

    // 2. 무적기
    m_skillManager.AddSkill(
        std::make_unique<InvincibleSkill>(
            m_entityManager,
            animationManager,
            3.0f,   // 지속시간
            12.0f   // 쿨타임
        )
    );

    // 3. 기본 공격 강화
    auto enhanceSkill = std::make_unique<EnhanceSkill>(
        m_entityManager,
        animationManager,
        10.0f,  // 지속시간
        15.0f,  // 쿨타임
        1.5f,   // 기본 공격 피해 배율
        1.5f,   // 기본 공격 범위 배율
        15,     // 검기 피해량
        600.0f, // 검기 속도 (사거리 / 0.6초)
        360.0f, // 검기 사거리 (기본 240의 1.5배)
        72.0f,  // 검기 판정 반경 (기본 48의 1.5배)
        2.0f,   // 공격 속도 배율
        3.0f    // 검기 출력 배율 (기본 2.0의 1.5배)
    );
    m_enhanceSkill = enhanceSkill.get();
    m_skillManager.AddSkill(std::move(enhanceSkill));

    // 4. 필살기
    m_skillManager.AddSkill(
        std::make_unique<UltimateSkill>(
            m_entityManager,
            animationManager,
            60,     // 기둥 하나당 피해량
            20.0f   // 쿨타임
        )
    );

    m_animator.Play("idle_down");
}

// =================================
// 피해 처리
// =================================

void Player::TakeDamage(int damage)
{
    // 사망 / 무적(스킬, 피격 후 무적) 상태면 무시
    if (!CanTakeDamage() || damage <= 0)
        return;

    Character::TakeDamage(damage);

    // 피격음 (몬스터와 공통)
    SoundManager::PlayEffect("hurt");

    // 공격 중이었다면 취소
    m_isAttacking = false;
    m_animator.SetPlaySpeed(1.0f);

    if (IsDead())
    {
        // 사망 연출 / 게임 오버 처리는 이후 단계에서 연결
        m_isHurt = false;
        return;
    }

    // 피격 경직 + 피격 후 무적
    m_isHurt = true;

    m_animator.Play(
        "hurt_" + m_facingDirection,
        false
    );

    m_hurtTimer = 0.4f;

    SetInvincible(m_hurtInvincibleTime);

    m_hitFlashTimer = m_hurtInvincibleTime;
}

// =================================
// 공격 / 스킬
// =================================

void Player::StartAttackAnimation(float deltaTime, float playSpeed)
{
    m_isAttacking = true;

    m_animator.Play(
        "attack_" + m_facingDirection,
        false
    );

    m_animator.SetPlaySpeed(playSpeed);

    m_animator.Update(deltaTime);
}

bool Player::UseBasicAttack()
{
    // 강화 버프 배율 반영 (버프가 없으면 1.0)
    if (m_basicAttack != nullptr && m_enhanceSkill != nullptr)
    {
        m_basicAttack->SetModifier(
            m_enhanceSkill->GetDamageMultiplier(),
            m_enhanceSkill->GetRangeMultiplier(),
            m_enhanceSkill->GetAttackSpeedMultiplier()
        );
    }

    auto targets = CollectTargets(m_entityManager, this);

    if (!m_skillManager.UseSkill(
        SKILL_BASIC_ATTACK,
        *this,
        targets))
    {
        return false;
    }

    // 강화 중이면 검기 발사
    if (m_enhanceSkill != nullptr)
    {
        m_enhanceSkill->OnBasicAttack(*this);
    }

    SoundManager::PlayEffect("sword_swing");

    return true;
}

bool Player::UseSkillSlot(SkillSlot slot)
{
    auto targets = CollectTargets(m_entityManager, this);

    return m_skillManager.UseSkill(
        slot,
        *this,
        targets
    );
}

const SkillManager& Player::GetSkillManager() const
{
    return m_skillManager;
}

// =================================
// 성장
// =================================

void Player::AddExperience(int amount)
{
    if (IsDead() || amount <= 0)
        return;

    m_exp += amount;

    // 요구량을 넘으면 레벨업 (한 번에 여러 레벨 가능)
    while (m_exp >= m_expToNext)
    {
        m_exp -= m_expToNext;

        ++m_level;
        m_upgradePoints += POINTS_PER_LEVEL;

        m_expToNext += EXP_INCREASE;
    }
}

int Player::GetLevel() const
{
    return m_level;
}

int Player::GetExp() const
{
    return m_exp;
}

int Player::GetExpToNext() const
{
    return m_expToNext;
}

int Player::GetUpgradePoints() const
{
    return m_upgradePoints;
}

int Player::GetMaxUpgradeLevel()
{
    return MAX_UPGRADE_LEVEL;
}

int Player::GetStatLevel(StatType stat) const
{
    if (stat < 0 || stat >= STAT_COUNT)
        return 0;

    return m_statLevels[stat];
}

bool Player::CanUpgradeStat(StatType stat) const
{
    if (stat < 0 || stat >= STAT_COUNT)
        return false;

    return m_upgradePoints > 0 &&
        m_statLevels[stat] < MAX_UPGRADE_LEVEL;
}

bool Player::UpgradeStat(StatType stat)
{
    if (!CanUpgradeStat(stat))
        return false;

    ++m_statLevels[stat];
    --m_upgradePoints;

    switch (stat)
    {
    case STAT_ATTACK:
        if (m_basicAttack != nullptr)
            m_basicAttack->SetDamage(GetAttackDamage());
        break;

    case STAT_MOVE_SPEED:
        SetMoveSpeed(
            BASE_MOVE_SPEED +
            MOVE_SPEED_PER_LEVEL * (m_statLevels[stat] - 1)
        );
        break;

    case STAT_MAX_HEALTH:
        // 늘어난 최대 체력만큼 현재 체력도 회복
        SetMaxHealth(
            BASE_MAX_HEALTH +
            MAX_HEALTH_PER_LEVEL * (m_statLevels[stat] - 1)
        );
        Heal(MAX_HEALTH_PER_LEVEL);
        break;

    default:
        break;
    }

    return true;
}

int Player::GetSkillLevel(SkillSlot slot) const
{
    const Skill* skill = m_skillManager.GetSkill(slot);

    return (skill != nullptr) ? skill->GetLevel() : 0;
}

bool Player::CanUpgradeSkill(SkillSlot slot) const
{
    // 기본 공격은 능력치(공격력)로 강화
    if (slot == SKILL_BASIC_ATTACK)
        return false;

    const Skill* skill = m_skillManager.GetSkill(slot);

    return m_upgradePoints > 0 &&
        skill != nullptr &&
        skill->CanLevelUp();
}

bool Player::UpgradeSkill(SkillSlot slot)
{
    if (!CanUpgradeSkill(slot))
        return false;

    Skill* skill = m_skillManager.GetSkill(slot);

    if (skill == nullptr || !skill->LevelUp())
        return false;

    --m_upgradePoints;

    return true;
}

int Player::GetAttackDamage() const
{
    return BASE_ATTACK +
        ATTACK_PER_LEVEL * (m_statLevels[STAT_ATTACK] - 1);
}

void Player::CheatMaxLevel()
{
    if (IsDead())
        return;

    // 남은 업그레이드 횟수 계산
    int needed = 0;

    for (int stat = 0; stat < STAT_COUNT; ++stat)
        needed += MAX_UPGRADE_LEVEL - m_statLevels[stat];

    for (int slot = SKILL_HEAL; slot < SKILL_COUNT; ++slot)
    {
        const Skill* skill = m_skillManager.GetSkill(slot);

        if (skill != nullptr)
            needed += skill->GetMaxLevel() - skill->GetLevel();
    }

    // 필요한 포인트가 모일 때까지 한 레벨씩 경험치 지급
    while (m_upgradePoints < needed)
    {
        AddExperience(m_expToNext - m_exp);
    }

    // 모든 능력치 / 스킬 업그레이드
    for (int stat = 0; stat < STAT_COUNT; ++stat)
    {
        while (UpgradeStat(static_cast<StatType>(stat)))
        {
        }
    }

    for (int slot = SKILL_HEAL; slot < SKILL_COUNT; ++slot)
    {
        while (UpgradeSkill(static_cast<SkillSlot>(slot)))
        {
        }
    }

    // 체력 가득 회복
    SetHealth(GetMaxHealth());
}

void Player::AddKill()
{
    ++m_killCount;
}

int Player::GetKillCount() const
{
    return m_killCount;
}

const Skill* Player::GetSkill(SkillSlot slot) const
{
    return m_skillManager.GetSkill(slot);
}

void Player::SetCollisionManager(
    const CollisionManager* collisionManager
)
{
    m_collisionManager = collisionManager;
}

// =================================
// 업데이트
// =================================

void Player::Update(float deltaTime)
{
    // 사망한 캐릭터는 업데이트하지 않음
    if (IsDead())
        return;

    UpdateCombatTimers(deltaTime);

    if (m_hitFlashTimer > 0.0f)
        m_hitFlashTimer -= deltaTime;

    m_skillManager.Update(deltaTime);

    // =================================
    // 0. 피격 경직 중인 경우
    // =================================

    if (m_isHurt)
    {
        m_animator.Update(deltaTime);

        m_hurtTimer -= deltaTime;

        if (m_animator.IsFinished() || m_hurtTimer <= 0.0f)
        {
            m_isHurt = false;
        }

        return;
    }

    // =================================
    // 1. 공격 중인 경우
    // =================================

    if (m_isAttacking)
    {
        m_animator.Update(deltaTime);

        if (m_animator.IsFinished())
        {
            m_isAttacking = false;

            // 공격 종료 후 기본 재생 속도로 복귀
            m_animator.SetPlaySpeed(1.0f);
        }

        return;
    }

    // =================================
    // 2. 스킬 입력 (K를 누른 상태에서 방향키)
    //    K를 누르고 있는 동안은 이동 / 방향 전환하지 않음
    // =================================

    if (m_inputManager.IsDown('K') ||
        m_inputManager.IsPress('K'))
    {
        if (m_inputManager.IsDown('W'))
        {
            // 필살기: 시전 동작으로 공격 애니메이션 사용
            if (UseSkillSlot(SKILL_ULTIMATE))
            {
                StartAttackAnimation(deltaTime);
                return;
            }
        }
        else if (m_inputManager.IsDown('S'))
        {
            UseSkillSlot(SKILL_HEAL);
        }
        else if (m_inputManager.IsDown('A'))
        {
            UseSkillSlot(SKILL_INVINCIBLE);
        }
        else if (m_inputManager.IsDown('D'))
        {
            UseSkillSlot(SKILL_ENHANCE);
        }

        m_animator.Play(
            "idle_" + m_facingDirection
        );

        m_animator.Update(deltaTime);

        return;
    }

    // =================================
    // 3. 이동 입력
    // =================================

    float moveX = 0.0f;
    float moveY = 0.0f;

    if (m_inputManager.IsPress('W'))
        moveY -= 1.0f;

    if (m_inputManager.IsPress('S'))
        moveY += 1.0f;

    if (m_inputManager.IsPress('A'))
        moveX -= 1.0f;

    if (m_inputManager.IsPress('D'))
        moveX += 1.0f;

    // =================================
    // 4. 바라보는 방향 갱신
    // =================================

    if (moveX < 0.0f)
        m_facingDirection = "left";
    else if (moveX > 0.0f)
        m_facingDirection = "right";
    else if (moveY < 0.0f)
        m_facingDirection = "up";
    else if (moveY > 0.0f)
        m_facingDirection = "down";

    // =================================
    // 5. 기본 공격 입력
    // =================================

    if (m_inputManager.IsDown('J'))
    {
        if (UseBasicAttack())
        {
            float attackSpeed = (m_enhanceSkill != nullptr)
                ? m_enhanceSkill->GetAttackSpeedMultiplier()
                : 1.0f;

            StartAttackAnimation(deltaTime, attackSpeed);
            return;
        }
    }

    // =================================
    // 6. 이동 및 애니메이션
    // =================================

    bool isMoving =
        (moveX != 0.0f || moveY != 0.0f);

    if (isMoving)
    {
        // 대각선 이동 속도 보정
        float length = std::sqrt(
            moveX * moveX + moveY * moveY
        );

        moveX /= length;
        moveY /= length;

        float deltaX = moveX * m_moveSpeed * deltaTime;
        float deltaY = moveY * m_moveSpeed * deltaTime;

        // 맵 충돌 처리 (벽을 따라 미끄러지듯 이동)
        if (m_collisionManager != nullptr)
        {
            m_collisionManager->MoveCharacter(*this, deltaX, deltaY);
        }
        else
        {
            m_position.x += deltaX;
            m_position.y += deltaY;
        }

        m_animator.Play(
            "walk_" + m_facingDirection
        );

        // 걷는 동안 일정 간격으로 발소리 (이동 속도가 빠를수록 자주)
        m_footstepTimer -= deltaTime;

        if (m_footstepTimer <= 0.0f)
        {
            SoundManager::PlayEffect("footstep");
            m_footstepTimer = 0.32f * (150.0f / m_moveSpeed);
        }
    }
    else
    {
        // 멈추면 다음 걸음은 바로 소리 나도록
        m_footstepTimer = 0.0f;

        m_animator.Play(
            "idle_" + m_facingDirection
        );
    }

    m_animator.Update(deltaTime);
}

void Player::Render() const
{
    if (IsDead())
        return;

    // 피격 후 무적 동안 깜빡임
    if (m_hitFlashTimer > 0.0f &&
        std::fmod(m_hitFlashTimer, 0.1f) < 0.05f)
    {
        return;
    }

    VEC2 scale{ 2.0f, 2.0f };

    m_animator.Render(m_position, scale);
}
