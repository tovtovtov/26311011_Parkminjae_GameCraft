#include "Mob.h"
#include "Player.h"

#include <cmath>
#include <algorithm>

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
    const std::string& animationPrefix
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
    m_deathAnimationStarted(false)
{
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

    int tileX = static_cast<int>(
        std::floor(m_position.x / tileSize)
        );

    int tileY = static_cast<int>(
        std::floor(m_position.y / tileSize)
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
    std::pair<int, int> homeTile = {
        static_cast<int>(
            std::floor(
                m_homePosition.x / m_groundMap.GetTileSize()
            )
        ),
        static_cast<int>(
            std::floor(
                m_homePosition.y / m_groundMap.GetTileSize()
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

    float targetX = static_cast<float>(
        targetTile.first * tileSize
        );

    float targetY = static_cast<float>(
        targetTile.second * tileSize
        );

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

void Mob::TakeDamage(int damage)
{
    if (IsDead())
        return;

    Character::TakeDamage(damage);

    if (IsDead())
    {
        m_deathAnimationStarted = true;

        m_animator.Play(
            m_animationPrefix +
            "_death_" +
            m_facingDirection,
            false
        );
    }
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

    float playerDistance = GetDistanceInTiles(
        m_player.GetPosition()
    );

    // 경로 재탐색 타이머
    m_repathTimer -= deltaTime;

    // =================================
    // 1. 상태 전환
    // =================================

    switch (m_state)
    {
    case AIState::PATROL:

        if (playerDistance <= m_detectionRange)
        {
            m_state = AIState::CHASE;

            m_path.clear();
            m_pathIndex = 0;

            m_repathTimer = 0.0f;
        }

        break;

    case AIState::CHASE:

        if (playerDistance > m_loseTargetRange)
        {
            m_state = AIState::RETURN;

            m_path.clear();
            m_pathIndex = 0;

            m_repathTimer = 0.0f;
        }

        break;

    case AIState::RETURN:

        // 복귀 도중 플레이어가 다시 감지되면 추적
        if (playerDistance <= m_detectionRange)
        {
            m_state = AIState::CHASE;

            m_path.clear();
            m_pathIndex = 0;

            m_repathTimer = 0.0f;
        }

        break;
    }

    // =================================
    // 2. 상태별 행동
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

        // 플레이어의 현재 타일을 목적지로 설정
        if (m_repathTimer <= 0.0f)
        {
            int tileSize = m_groundMap.GetTileSize();

            int playerTileX = static_cast<int>(
                std::floor(
                    m_player.GetPosition().x / tileSize
                )
                );

            int playerTileY = static_cast<int>(
                std::floor(
                    m_player.GetPosition().y / tileSize
                )
                );

            SetPathTo(playerTileX, playerTileY);

            // 매 프레임이 아닌 일정 간격으로 경로 재계산
            m_repathTimer = 0.35f;
        }

        break;

    case AIState::RETURN:

        // 최초 생성 위치로 복귀
        if (m_repathTimer <= 0.0f)
        {
            int tileSize = m_groundMap.GetTileSize();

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
            m_state = AIState::PATROL;

            m_path.clear();
            m_pathIndex = 0;

            m_repathTimer = 0.0f;
        }

        break;
    }

    // =================================
    // 3. 경로 이동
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