#include "Mob.h"
#include "Player.h"
#include "SoundManager.h"

#include <cmath>
#include <algorithm>
#include <limits>

Mob::Mob(
    const VEC2& spawnPosition,
    Player& player,
    const MapData& groundMap,
    const MapData& wallMap,
    const AnimationManager& animationManager,
    int maxHealth,
    float moveSpeed,
    float detectionRange,
    float loseTargetRange,
    int minWanderRadius,
    int maxWanderRadius,
    const std::string& animationPrefix,
    int attackDamage,
    float attackRange,
    float attackCooldown,
    int expReward
)
    : Character(
        spawnPosition,
        maxHealth,
        moveSpeed
    ),
    m_player(player),
    m_groundMap(groundMap),
    m_wallMap(wallMap),
    m_animator(animationManager),
    m_state(AIState::PATROL),
    m_homePosition(spawnPosition),
    m_wanderTarget({ -1, -1 }),
    m_wanderRadiusTiles(5),
    m_detectionRange(detectionRange),
    m_loseTargetRange(loseTargetRange),
    m_animationPrefix(animationPrefix),
    m_pathIndex(0),
    m_repathTimer(0.0f),
    m_randomEngine(std::random_device{}()),
    m_deathAnimationStarted(false),
    m_attackDamage(attackDamage),
    m_attackRange(attackRange),
    m_attackCooldown(attackCooldown),
    m_attackCooldownTimer(0.0f),
    m_attackHitFrame(3),
    m_attackHitApplied(false),
    m_hurtDuration(0.25f),
    m_hurtTimer(0.0f),
    m_knockbackSpeed(220.0f),
    m_knockbackVelocity{ 0.0f, 0.0f },
    m_expReward(expReward)
{
    // 48x48 프레임을 2배로 그리므로 몸 중심은 좌상단 기준 (48, 52)
    SetCenterOffset({ 48.0f, 52.0f });

    // 맵 충돌 박스: 발 부분 (좌상단 기준 중심 (48, 72), 24 x 14)
    // 타일 / 경로 계산은 이 발 위치 기준
    SetCollisionBox({ 48.0f, 72.0f }, { 24.0f, 14.0f });

    // 몬스터마다 배회 반경을 무작위로 설정
    if (minWanderRadius < 1)
        minWanderRadius = 1;

    if (maxWanderRadius < minWanderRadius)
        maxWanderRadius = minWanderRadius;

    std::uniform_int_distribution<int> radiusDistribution(
        minWanderRadius,
        maxWanderRadius
    );

    m_wanderRadiusTiles = radiusDistribution(
        m_randomEngine
    );

    // 초기 배회 목적지 설정
    ChooseWanderTarget();

    PlayMovementAnimation(false);
}

// =================================
// 현재 위치를 타일 좌표로 변환
// =================================

std::pair<int, int> Mob::GetCurrentTile() const
{
    int tileSize = m_groundMap.GetTileSize();

    // 발 위치 기준 타일
    VEC2 foot = GetFootPosition();

    int tileX = static_cast<int>(
        std::floor(foot.x / tileSize)
        );

    int tileY = static_cast<int>(
        std::floor(foot.y / tileSize)
        );

    return { tileX, tileY };
}

// =================================
// 거리 계산
// =================================

float Mob::GetDistanceInTiles(
    const VEC2& position
) const
{
    float dx = position.x - m_position.x;
    float dy = position.y - m_position.y;

    float distance = std::sqrt(
        dx * dx + dy * dy
    );

    return distance / m_groundMap.GetTileSize();
}

// =================================
// A* 경로 설정
// =================================

bool Mob::SetPathTo(int tileX, int tileY)
{
    std::pair<int, int> currentTile = GetCurrentTile();

    m_path.clear();
    m_pathIndex = 0;

    return Pathfinder::FindPath(
        m_groundMap,
        m_wallMap,
        currentTile.first,
        currentTile.second,
        tileX,
        tileY,
        m_path
    );
}

// =================================
// 무작위 배회 목적지 선택
// =================================

bool Mob::ChooseWanderTarget()
{
    // 생성 위치의 발 기준 타일
    std::pair<int, int> homeTile = {
        static_cast<int>(
            std::floor(
                (m_homePosition.x + m_collisionOffset.x) /
                m_groundMap.GetTileSize()
            )
        ),
        static_cast<int>(
            std::floor(
                (m_homePosition.y + m_collisionOffset.y) /
                m_groundMap.GetTileSize()
            )
        )
    };

    std::uniform_int_distribution<int> offsetDistribution(
        -m_wanderRadiusTiles,
        m_wanderRadiusTiles
    );

    // 적절한 목적지를 찾을 때까지 최대 50회 시도
    for (int attempt = 0; attempt < 50; ++attempt)
    {
        int offsetX = offsetDistribution(m_randomEngine);
        int offsetY = offsetDistribution(m_randomEngine);

        // 원형 배회 범위를 벗어나면 제외
        if (offsetX * offsetX + offsetY * offsetY >
            m_wanderRadiusTiles * m_wanderRadiusTiles)
        {
            continue;
        }

        int targetX = homeTile.first + offsetX;
        int targetY = homeTile.second + offsetY;

        // 이동 불가능한 타일이면 제외
        if (!m_groundMap.IsWalkable(
            targetX,
            targetY,
            m_wallMap))
        {
            continue;
        }

        // 실제로 이동 가능한 경로가 있는지 확인
        if (!SetPathTo(targetX, targetY))
            continue;

        // 현재 위치와 동일한 위치는 제외
        if (m_path.empty())
            continue;

        m_wanderTarget = { targetX, targetY };

        return true;
    }

    m_path.clear();
    m_pathIndex = 0;

    return false;
}

// =================================
// 경로를 따라 이동
// =================================

void Mob::FollowPath(float deltaTime)
{
    if (m_pathIndex >= m_path.size())
    {
        PlayMovementAnimation(false);
        return;
    }

    int tileSize = m_groundMap.GetTileSize();

    const auto& targetTile = m_path[m_pathIndex];

    // 발 위치가 타일 중앙에 오는 m_position 계산
    float targetX = static_cast<float>(
        targetTile.first * tileSize + tileSize / 2
        ) - m_collisionOffset.x;

    float targetY = static_cast<float>(
        targetTile.second * tileSize + tileSize / 2
        ) - m_collisionOffset.y;

    float dx = targetX - m_position.x;
    float dy = targetY - m_position.y;

    float distance = std::sqrt(
        dx * dx + dy * dy
    );

    if (distance <= 1.0f)
    {
        m_position.x = targetX;
        m_position.y = targetY;

        ++m_pathIndex;

        if (m_pathIndex >= m_path.size())
        {
            PlayMovementAnimation(false);
            return;
        }

        FollowPath(deltaTime);
        return;
    }

    // 이동 방향 정규화
    float moveX = dx / distance;
    float moveY = dy / distance;

    // 바라보는 방향 설정
    if (std::abs(dx) > std::abs(dy))
    {
        m_facingDirection = (dx < 0.0f)
            ? "left"
            : "right";
    }
    else
    {
        m_facingDirection = (dy < 0.0f)
            ? "up"
            : "down";
    }

    // 이동
    float moveDistance = m_moveSpeed * deltaTime;

    if (moveDistance >= distance)
    {
        m_position.x = targetX;
        m_position.y = targetY;

        ++m_pathIndex;
    }
    else
    {
        m_position.x += moveX * moveDistance;
        m_position.y += moveY * moveDistance;
    }

    PlayMovementAnimation(true);
}

// =================================
// 애니메이션
// =================================

void Mob::PlayMovementAnimation(bool isMoving)
{
    std::string animationName = m_animationPrefix;

    if (isMoving)
        animationName += "_walk_";
    else
        animationName += "_idle_";

    animationName += m_facingDirection;

    m_animator.Play(animationName);
}

// =================================
// 플레이어와의 몸 중심 거리 (픽셀)
// =================================

float Mob::GetPlayerDistance() const
{
    VEC2 myCenter = GetCenter();
    VEC2 playerCenter = m_player.GetCenter();

    float dx = playerCenter.x - myCenter.x;
    float dy = playerCenter.y - myCenter.y;

    return std::sqrt(dx * dx + dy * dy);
}

// =================================
// 플레이어 방향 바라보기
// =================================

void Mob::FacePlayer()
{
    VEC2 myCenter = GetCenter();
    VEC2 playerCenter = m_player.GetCenter();

    float dx = playerCenter.x - myCenter.x;
    float dy = playerCenter.y - myCenter.y;

    if (std::abs(dx) > std::abs(dy))
    {
        m_facingDirection = (dx < 0.0f)
            ? "left"
            : "right";
    }
    else
    {
        m_facingDirection = (dy < 0.0f)
            ? "up"
            : "down";
    }
}

// =================================
// 상태 전환
// =================================

void Mob::ChangeState(AIState state)
{
    m_state = state;

    m_path.clear();
    m_pathIndex = 0;

    m_repathTimer = 0.0f;
}

// =================================
// 공격
// =================================

void Mob::StartAttack()
{
    ChangeState(AIState::ATTACK);

    m_attackHitApplied = false;

    FacePlayer();

    m_animator.Play(
        m_animationPrefix +
        "_attack_" +
        m_facingDirection,
        false
    );
}

void Mob::UpdateAttack(float deltaTime)
{
    m_animator.Update(deltaTime);

    // 지정 프레임에 한 번만 피해 적용
    if (!m_attackHitApplied &&
        m_animator.GetCurrentFrame() >= m_attackHitFrame)
    {
        m_attackHitApplied = true;

        // 공격 도중 플레이어가 벗어났으면 빗나감 (약간의 여유 허용)
        if (!m_player.IsDead() &&
            GetPlayerDistance() <= m_attackRange * 1.25f)
        {
            m_player.TakeDamage(m_attackDamage);
        }
    }

    if (m_animator.IsFinished())
    {
        m_attackCooldownTimer = m_attackCooldown;

        ChangeState(AIState::CHASE);

        PlayMovementAnimation(false);
    }
}

// =================================
// 넉백
// =================================

void Mob::ApplyKnockback(float deltaTime)
{
    if (m_knockbackVelocity.x == 0.0f &&
        m_knockbackVelocity.y == 0.0f)
    {
        return;
    }

    // 경직 시간에 비례해 감속
    float ratio = std::clamp(
        m_hurtTimer / m_hurtDuration,
        0.0f,
        1.0f
    );

    VEC2 next{
        m_position.x + m_knockbackVelocity.x * ratio * deltaTime,
        m_position.y + m_knockbackVelocity.y * ratio * deltaTime
    };

    int tileSize = m_groundMap.GetTileSize();

    // 발 위치 기준 타일 검사
    int tileX = static_cast<int>(
        std::floor((next.x + m_collisionOffset.x) / tileSize)
        );

    int tileY = static_cast<int>(
        std::floor((next.y + m_collisionOffset.y) / tileSize)
        );

    // 이동 불가 타일이면 넉백 중단
    if (!m_groundMap.IsWalkable(tileX, tileY, m_wallMap))
    {
        m_knockbackVelocity = { 0.0f, 0.0f };
        return;
    }

    m_position = next;
}

// =================================
// 피해 처리
// =================================

void Mob::TakeDamage(int damage)
{
    if (!CanTakeDamage() || damage <= 0)
        return;

    Character::TakeDamage(damage);

    if (IsDead())
    {
        m_hurtTimer = 0.0f;
        m_knockbackVelocity = { 0.0f, 0.0f };

        m_deathAnimationStarted = true;

        m_animator.Play(
            m_animationPrefix +
            "_death_" +
            m_facingDirection,
            false
        );

        // 처치 경험치 / 처치 수
        m_player.AddExperience(m_expReward);
        m_player.AddKill();

        SoundManager::PlayEffect("mob_death");

        return;
    }

    // 피격음 (플레이어와 공통)
    SoundManager::PlayEffect("hurt");

    // 공격 도중 피격되면 공격 취소 + 짧은 쿨타임
    if (m_state == AIState::ATTACK)
    {
        m_attackCooldownTimer = (std::max)(
            m_attackCooldownTimer,
            m_attackCooldown * 0.5f
        );
    }

    // 맞으면 플레이어 추적
    ChangeState(AIState::CHASE);

    // 피격 경직
    m_hurtTimer = m_hurtDuration;

    // 플레이어 반대 방향으로 넉백
    VEC2 myCenter = GetCenter();
    VEC2 playerCenter = m_player.GetCenter();

    float dx = myCenter.x - playerCenter.x;
    float dy = myCenter.y - playerCenter.y;

    float length = std::sqrt(dx * dx + dy * dy);

    if (length > 0.001f)
    {
        m_knockbackVelocity = {
            dx / length * m_knockbackSpeed,
            dy / length * m_knockbackSpeed
        };
    }
    else
    {
        m_knockbackVelocity = { 0.0f, 0.0f };
    }

    PlayMovementAnimation(false);
}

// =================================
// AI 업데이트
// =================================

void Mob::Update(float deltaTime)
{
    // 사망 상태라면 AI를 중단하고 사망 애니메이션만 재생
    if (IsDead())
    {
        if (m_deathAnimationStarted)
        {
            m_animator.Update(deltaTime);

            if (m_animator.IsFinished())
            {
                SetActive(false);
            }
        }

        return;
    }

    UpdateCombatTimers(deltaTime);

    if (m_attackCooldownTimer > 0.0f)
        m_attackCooldownTimer -= deltaTime;

    // =================================
    // 0. 피격 경직
    // =================================

    if (m_hurtTimer > 0.0f)
    {
        m_hurtTimer -= deltaTime;

        ApplyKnockback(deltaTime);

        m_animator.Update(deltaTime);

        return;
    }

    // =================================
    // 1. 공격 진행
    // =================================

    if (m_state == AIState::ATTACK)
    {
        UpdateAttack(deltaTime);
        return;
    }

    const int tileSize = m_groundMap.GetTileSize();

    // 플레이어 사망 시 감지하지 않음
    float playerDistance = m_player.IsDead()
        ? (std::numeric_limits<float>::max)()
        : GetPlayerDistance() / tileSize;

    // 경로 재탐색 타이머
    m_repathTimer -= deltaTime;

    // =================================
    // 2. 상태 전환
    // =================================

    switch (m_state)
    {
    case AIState::PATROL:

        if (playerDistance <= m_detectionRange)
            ChangeState(AIState::CHASE);

        break;

    case AIState::CHASE:

        if (playerDistance > m_loseTargetRange)
            ChangeState(AIState::RETURN);

        break;

    case AIState::RETURN:

        // 복귀 도중 플레이어가 다시 감지되면 추적
        if (playerDistance <= m_detectionRange)
            ChangeState(AIState::CHASE);

        break;

    default:
        break;
    }

    // =================================
    // 3. 상태별 행동
    // =================================

    switch (m_state)
    {
    case AIState::PATROL:

        // 배회 목적지에 도착하면 새 목적지 선택
        if (m_pathIndex >= m_path.size())
        {
            if (m_repathTimer <= 0.0f)
            {
                ChooseWanderTarget();

                m_repathTimer = 1.0f;
            }
        }

        break;

    case AIState::CHASE:
    {
        // 공격 거리 안이면 정지 후 공격
        if (playerDistance * tileSize <= m_attackRange)
        {
            FacePlayer();

            if (m_attackCooldownTimer <= 0.0f)
            {
                StartAttack();
                return;
            }

            PlayMovementAnimation(false);
            m_animator.Update(deltaTime);
            return;
        }

        // 플레이어 발 위치 타일로 경로 계산
        if (m_repathTimer <= 0.0f)
        {
            VEC2 playerFoot = m_player.GetFootPosition();

            SetPathTo(
                static_cast<int>(std::floor(playerFoot.x / tileSize)),
                static_cast<int>(std::floor(playerFoot.y / tileSize))
            );

            // 매 프레임이 아닌 일정 간격으로 경로 갱신
            m_repathTimer = 0.35f;
        }

        break;
    }

    case AIState::RETURN:

        // 원래 생성 위치로 복귀
        if (m_repathTimer <= 0.0f)
        {
            int homeTileX = static_cast<int>(
                std::floor(
                    m_homePosition.x / tileSize
                )
                );

            int homeTileY = static_cast<int>(
                std::floor(
                    m_homePosition.y / tileSize
                )
                );

            SetPathTo(homeTileX, homeTileY);

            m_repathTimer = 0.75f;
        }

        // 복귀 완료
        if (GetDistanceInTiles(m_homePosition) < 0.2f)
        {
            ChangeState(AIState::PATROL);
        }

        break;

    default:
        break;
    }

    // =================================
    // 4. 경로 이동
    // =================================

    FollowPath(deltaTime);

    // 애니메이션 갱신
    m_animator.Update(deltaTime);
}

// =================================
// 렌더링
// =================================

void Mob::Render() const
{
    // 피격 경직 중 깜빡임
    if (m_hurtTimer > 0.0f &&
        std::fmod(m_hurtTimer, 0.08f) < 0.04f)
    {
        return;
    }

    VEC2 scale = { 2.0f, 2.0f };

    m_animator.Render(m_position, scale);
}

// =================================
// 현재 AI 상태 반환
// =================================

Mob::AIState Mob::GetAIState() const
{
    return m_state;
}
