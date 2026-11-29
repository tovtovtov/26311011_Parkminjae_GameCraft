#include "Boss.h"
#include "Player.h"
#include "CollisionManager.h"
#include "SoundManager.h"

#include <cmath>
#include <algorithm>

namespace
{
    // =================================
    // 스프라이트 (Boss_Right / Boss_Left, 128x64 프레임)
    // =================================

    const float SCALE = 4.0f;

    // 프레임 안에서 몸통 중심 x (오른쪽 시트 / 왼쪽 시트는 좌우 반전)
    const float BODY_ANCHOR_X_RIGHT = 31.0f;
    const float BODY_ANCHOR_X_LEFT = 128.0f - 31.0f;

    // 프레임 안에서 발 위치 y
    const float FOOT_ANCHOR_Y = 50.0f;

    // 대시 프레임별 몸통 이동량 (스프라이트 픽셀, 시작 대비)
    const float DASH_BODY_OFFSET[] = { 0.0f, 32.0f, 53.0f, 69.0f, 69.0f, 63.0f, 62.0f };
    const int DASH_FRAME_COUNT = 7;

    // 대시 최종 이동 거리 (월드 픽셀)
    const float DASH_DISTANCE = 62.0f * SCALE;

    // =================================
    // 행동 수치 (임시값, 최종 점검 때 조정)
    // =================================

    const float SPAWN_DURATION = 1.5f;      // 등장 대기 (무적)
    const float PHASE_CHANGE_DURATION = 0.8f;

    const float COMBO_RANGE = 130.0f;       // 콤보 시작 거리
    const float COMBO_COOLDOWN = 2.5f;

    const float DASH_MIN_RANGE = 160.0f;    // 대시 시작 거리
    const float DASH_MAX_RANGE = 330.0f;
    const float DASH_HEIGHT_TOLERANCE = 40.0f;
    const float DASH_COOLDOWN = 5.0f;

    const float STOP_DISTANCE = 70.0f;      // 이보다 가까우면 이동하지 않음

    // 콤보 타격: 프레임 / 반경 / 피해
    struct ComboHit
    {
        int frame;
        float radius;
        int damage;
    };

    const ComboHit COMBO_HITS[] =
    {
        { 4, 110.0f, 12 },      // 주변 원형 베기
        { 8, 110.0f, 15 },      // 올려 베기
        { 10, 90.0f, 10 }       // 회전 베기
    };

    // 대시 타격
    const int DASH_SWEEP_FRAME = 1;         // 돌진 베기 (경로 전체)
    const float DASH_SWEEP_WIDTH = 50.0f;
    const int DASH_SWEEP_DAMAGE = 20;

    const int DASH_END_FRAME = 5;           // 도착 지점 베기
    const float DASH_END_RADIUS = 100.0f;
    const int DASH_END_DAMAGE = 15;

    // 2페이즈 배율
    const float PHASE_TWO_SPEED = 1.3f;
    const float PHASE_TWO_COOLDOWN = 0.6f;
    const float PHASE_TWO_DAMAGE = 1.3f;
    const float PHASE_TWO_ANIMATION = 1.25f;

    // 처치 경험치
    const int EXP_REWARD = 100;

    // 색상
    const DWORD COLOR_NORMAL = 0xFFFFFFFF;
    const DWORD COLOR_PHASE_TWO = 0xFFFFC0C0;
    const DWORD COLOR_HIT_FLASH = 0xFFFF5050;
}

Boss::Boss(
    const VEC2& footPosition,
    Player& player,
    const MapData& groundMap,
    const MapData& blockMap,
    const CollisionManager& collisionManager,
    const AnimationManager& animationManager,
    int maxHealth,
    float moveSpeed
)
    : Character(
        VEC2{ 0.0f, 0.0f },
        maxHealth,
        moveSpeed
    ),
    m_player(player),
    m_groundMap(groundMap),
    m_blockMap(blockMap),
    m_collisionManager(collisionManager),
    m_animator(animationManager),
    m_state(BossState::SPAWN),
    m_stateTimer(SPAWN_DURATION),
    m_isPhaseTwo(false),
    m_pathIndex(0),
    m_repathTimer(0.0f),
    m_comboCooldownTimer(1.0f),
    m_dashCooldownTimer(3.0f),
    m_appliedHits(0),
    m_dashStartFoot{ 0.0f, 0.0f },
    m_dashDirection(1.0f),
    m_hitFlashTimer(0.0f),
    m_rewardGiven(false)
{
    // 발 위치 / 몸 중심 (m_position 기준, 오른쪽 시트 좌상단 기준값)
    SetCollisionBox(
        { BODY_ANCHOR_X_RIGHT * SCALE, FOOT_ANCHOR_Y * SCALE },
        { 40.0f, 20.0f }
    );

    SetCenterOffset({
        BODY_ANCHOR_X_RIGHT * SCALE,
        (FOOT_ANCHOR_Y - 12.0f) * SCALE
    });

    // 무거운 캐릭터: 다른 캐릭터를 밀어내지만 자신은 밀리지 않음
    SetPushable(false);

    // 발 위치 기준으로 배치
    SetPosition(VEC2{
        footPosition.x - m_collisionOffset.x,
        footPosition.y - m_collisionOffset.y
    });

    // 등장 중 무적
    SetInvincible(SPAWN_DURATION);

    FacePlayer();
    PlayAnimation("idle", true);
}

// =================================
// 보조 함수
// =================================

void Boss::PlayAnimation(const std::string& action, bool loop)
{
    std::string side =
        (m_facingDirection == "left") ? "left" : "right";

    m_animator.Play("boss_" + action + "_" + side, loop);
}

void Boss::FacePlayer()
{
    float dx = m_player.GetCenter().x - GetCenter().x;

    if (dx < -4.0f)
        m_facingDirection = "left";
    else if (dx > 4.0f)
        m_facingDirection = "right";
}

float Boss::GetPlayerDistance() const
{
    VEC2 a = GetCenter();
    VEC2 b = m_player.GetCenter();

    float dx = b.x - a.x;
    float dy = b.y - a.y;

    return std::sqrt(dx * dx + dy * dy);
}

float Boss::GetSpeedMultiplier() const
{
    return m_isPhaseTwo ? PHASE_TWO_SPEED : 1.0f;
}

float Boss::GetCooldownMultiplier() const
{
    return m_isPhaseTwo ? PHASE_TWO_COOLDOWN : 1.0f;
}

float Boss::GetDamageMultiplier() const
{
    return m_isPhaseTwo ? PHASE_TWO_DAMAGE : 1.0f;
}

std::pair<int, int> Boss::GetFootTile() const
{
    int tileSize = m_groundMap.GetTileSize();
    VEC2 foot = GetFootPosition();

    return {
        static_cast<int>(std::floor(foot.x / tileSize)),
        static_cast<int>(std::floor(foot.y / tileSize))
    };
}

bool Boss::SetPathTo(int tileX, int tileY)
{
    std::pair<int, int> start = GetFootTile();

    m_path.clear();
    m_pathIndex = 0;

    return Pathfinder::FindPath(
        m_groundMap,
        m_blockMap,
        start.first,
        start.second,
        tileX,
        tileY,
        m_path
    );
}

void Boss::FollowPath(float deltaTime)
{
    if (m_pathIndex >= m_path.size())
    {
        PlayAnimation("idle", true);
        return;
    }

    int tileSize = m_groundMap.GetTileSize();

    const auto& tile = m_path[m_pathIndex];

    // 발 위치가 타일 중앙에 오도록
    float targetX = tile.first * tileSize + tileSize * 0.5f - m_collisionOffset.x;
    float targetY = tile.second * tileSize + tileSize * 0.5f - m_collisionOffset.y;

    float dx = targetX - m_position.x;
    float dy = targetY - m_position.y;

    float distance = std::sqrt(dx * dx + dy * dy);

    float moveDistance = m_moveSpeed * GetSpeedMultiplier() * deltaTime;

    if (distance <= moveDistance || distance < 0.5f)
    {
        m_position.x = targetX;
        m_position.y = targetY;
        ++m_pathIndex;
    }
    else
    {
        m_position.x += dx / distance * moveDistance;
        m_position.y += dy / distance * moveDistance;
    }

    // 좌우 방향만 사용
    if (dx < -0.5f)
        m_facingDirection = "left";
    else if (dx > 0.5f)
        m_facingDirection = "right";

    PlayAnimation("run", true);
}

void Boss::HitCircle(const VEC2& center, float radius, int damage)
{
    if (m_player.IsDead())
        return;

    VEC2 target = m_player.GetCenter();

    float dx = target.x - center.x;
    float dy = target.y - center.y;

    if (dx * dx + dy * dy <= radius * radius)
    {
        m_player.TakeDamage(static_cast<int>(damage * GetDamageMultiplier()));
    }
}

bool Boss::TryHitFrame(int frame)
{
    if (frame < 0 || frame >= 32)
        return false;

    if (m_animator.GetCurrentFrame() < frame)
        return false;

    unsigned int bit = 1u << frame;

    if (m_appliedHits & bit)
        return false;

    m_appliedHits |= bit;

    return true;
}

// =================================
// 공격
// =================================

void Boss::StartCombo()
{
    m_state = BossState::COMBO;
    m_appliedHits = 0;

    FacePlayer();

    PlayAnimation("combo", false);
    m_animator.SetPlaySpeed(m_isPhaseTwo ? PHASE_TWO_ANIMATION : 1.0f);
}

bool Boss::CanDashTo(float direction) const
{
    VEC2 start = GetPosition();

    // 대시 경로를 짧은 간격으로 나눠 충돌 확인
    for (float distance = 16.0f; distance <= DASH_DISTANCE; distance += 16.0f)
    {
        VEC2 position{ start.x + direction * distance, start.y };

        if (!m_collisionManager.CanPlace(*this, position))
            return false;
    }

    return true;
}

void Boss::StartDash()
{
    m_state = BossState::DASH;
    m_appliedHits = 0;

    FacePlayer();

    m_dashDirection = (m_facingDirection == "left") ? -1.0f : 1.0f;
    m_dashStartFoot = GetFootPosition();

    PlayAnimation("dash", false);
    m_animator.SetPlaySpeed(m_isPhaseTwo ? PHASE_TWO_ANIMATION : 1.0f);
}

void Boss::UpdateCombo(float deltaTime)
{
    m_animator.Update(deltaTime);

    for (const ComboHit& hit : COMBO_HITS)
    {
        if (TryHitFrame(hit.frame))
        {
            SoundManager::PlayEffect("sword_swing");
            HitCircle(GetCenter(), hit.radius, hit.damage);
        }
    }

    if (m_animator.IsFinished())
    {
        m_comboCooldownTimer = COMBO_COOLDOWN * GetCooldownMultiplier();

        m_state = BossState::CHASE;
        m_animator.SetPlaySpeed(1.0f);
        PlayAnimation("run", true);
    }
}

void Boss::UpdateDash(float deltaTime)
{
    m_animator.Update(deltaTime);

    // 스프라이트 안의 몸통 이동에 맞춰 실제 위치 이동
    int frame = (std::min)(m_animator.GetCurrentFrame(), DASH_FRAME_COUNT - 1);

    VEC2 foot{
        m_dashStartFoot.x + m_dashDirection * DASH_BODY_OFFSET[frame] * SCALE,
        m_dashStartFoot.y
    };

    SetPosition(VEC2{
        foot.x - m_collisionOffset.x,
        foot.y - m_collisionOffset.y
    });

    // 돌진 베기: 시작점 ~ 도착점 직선 위의 플레이어
    if (TryHitFrame(DASH_SWEEP_FRAME) && !m_player.IsDead())
    {
        SoundManager::PlayEffect("sword_swing");

        float centerY = m_dashStartFoot.y - (m_collisionOffset.y - m_centerOffset.y);
        float startX = m_dashStartFoot.x;
        float endX = startX + m_dashDirection * DASH_DISTANCE;

        VEC2 target = m_player.GetCenter();

        float minX = (std::min)(startX, endX);
        float maxX = (std::max)(startX, endX);

        if (target.x >= minX - 20.0f && target.x <= maxX + 20.0f &&
            std::abs(target.y - centerY) <= DASH_SWEEP_WIDTH)
        {
            m_player.TakeDamage(
                static_cast<int>(DASH_SWEEP_DAMAGE * GetDamageMultiplier())
            );
        }
    }

    // 도착 지점 베기
    if (TryHitFrame(DASH_END_FRAME))
    {
        SoundManager::PlayEffect("sword_swing");

        HitCircle(GetCenter(), DASH_END_RADIUS, DASH_END_DAMAGE);
    }

    if (m_animator.IsFinished())
    {
        m_dashCooldownTimer = DASH_COOLDOWN * GetCooldownMultiplier();

        m_state = BossState::CHASE;
        m_repathTimer = 0.0f;
        m_animator.SetPlaySpeed(1.0f);
        PlayAnimation("run", true);
    }
}

// =================================
// 추적
// =================================

void Boss::UpdateChase(float deltaTime)
{
    if (m_player.IsDead())
    {
        PlayAnimation("idle", true);
        m_animator.Update(deltaTime);
        return;
    }

    float distance = GetPlayerDistance();

    VEC2 myCenter = GetCenter();
    VEC2 playerCenter = m_player.GetCenter();

    float dx = playerCenter.x - myCenter.x;
    float dy = playerCenter.y - myCenter.y;

    // 근거리: 콤보
    if (m_comboCooldownTimer <= 0.0f && distance <= COMBO_RANGE)
    {
        StartCombo();
        return;
    }

    // 중거리 + 같은 높이 + 경로가 비어 있음: 대시
    if (m_dashCooldownTimer <= 0.0f &&
        distance >= DASH_MIN_RANGE &&
        distance <= DASH_MAX_RANGE &&
        std::abs(dy) <= DASH_HEIGHT_TOLERANCE &&
        CanDashTo(dx < 0.0f ? -1.0f : 1.0f))
    {
        StartDash();
        return;
    }

    // 너무 가까우면 제자리에서 플레이어를 바라봄
    if (distance <= STOP_DISTANCE)
    {
        FacePlayer();
        PlayAnimation("idle", true);
        m_animator.Update(deltaTime);
        return;
    }

    // 플레이어 발 위치 타일로 경로 갱신 (거리 제한 없이 계속 추적)
    m_repathTimer -= deltaTime;

    if (m_repathTimer <= 0.0f)
    {
        int tileSize = m_groundMap.GetTileSize();
        VEC2 playerFoot = m_player.GetFootPosition();

        SetPathTo(
            static_cast<int>(std::floor(playerFoot.x / tileSize)),
            static_cast<int>(std::floor(playerFoot.y / tileSize))
        );

        m_repathTimer = 0.3f;
    }

    FollowPath(deltaTime);
    m_animator.Update(deltaTime);
}

// =================================
// 피해
// =================================

void Boss::TakeDamage(int damage)
{
    if (m_state == BossState::DEAD)
        return;

    if (!CanTakeDamage() || damage <= 0)
        return;

    Character::TakeDamage(damage);

    m_hitFlashTimer = 0.12f;

    if (IsDead())
    {
        SoundManager::PlayEffect("mob_death");

        m_state = BossState::DEAD;

        m_animator.SetPlaySpeed(1.0f);
        PlayAnimation("death", false);

        if (!m_rewardGiven)
        {
            m_rewardGiven = true;
            m_player.AddExperience(EXP_REWARD);
            m_player.AddKill();
        }

        return;
    }

    // 피격음 (플레이어 / 몬스터 공통)
    SoundManager::PlayEffect("hurt");

    // 체력 50% 이하: 2페이즈 전환 (경직 + 무적)
    if (!m_isPhaseTwo && m_health * 2 <= m_maxHealth)
    {
        m_isPhaseTwo = true;

        m_state = BossState::HIT;
        m_stateTimer = PHASE_CHANGE_DURATION;

        SetInvincible(PHASE_CHANGE_DURATION);

        m_path.clear();
        m_pathIndex = 0;

        m_animator.SetPlaySpeed(1.0f);
        PlayAnimation("hit", true);
    }
}

// =================================
// 업데이트 / 렌더링
// =================================

void Boss::Update(float deltaTime)
{
    UpdateCombatTimers(deltaTime);

    if (m_hitFlashTimer > 0.0f)
        m_hitFlashTimer -= deltaTime;

    if (m_comboCooldownTimer > 0.0f)
        m_comboCooldownTimer -= deltaTime;

    if (m_dashCooldownTimer > 0.0f)
        m_dashCooldownTimer -= deltaTime;

    switch (m_state)
    {
    case BossState::SPAWN:

        m_stateTimer -= deltaTime;
        m_animator.Update(deltaTime);

        if (m_stateTimer <= 0.0f)
            m_state = BossState::CHASE;

        break;

    case BossState::CHASE:
        UpdateChase(deltaTime);
        break;

    case BossState::COMBO:
        UpdateCombo(deltaTime);
        break;

    case BossState::DASH:
        UpdateDash(deltaTime);
        break;

    case BossState::HIT:

        m_stateTimer -= deltaTime;
        m_animator.Update(deltaTime);

        if (m_stateTimer <= 0.0f)
        {
            m_state = BossState::CHASE;
            m_repathTimer = 0.0f;
        }

        break;

    case BossState::DEAD:

        // 사망 애니메이션 후 마지막 프레임 유지
        m_animator.Update(deltaTime);
        break;
    }
}

void Boss::Render() const
{
    // 대시 중에는 스프라이트 안에서 몸통이 움직이므로 시작 위치 기준으로 출력
    VEC2 foot = (m_state == BossState::DASH)
        ? m_dashStartFoot
        : GetFootPosition();

    float anchorX = (m_facingDirection == "left")
        ? BODY_ANCHOR_X_LEFT
        : BODY_ANCHOR_X_RIGHT;

    VEC2 drawPosition{
        foot.x - anchorX * SCALE,
        foot.y - FOOT_ANCHOR_Y * SCALE
    };

    DWORD color = m_isPhaseTwo ? COLOR_PHASE_TWO : COLOR_NORMAL;

    if (m_hitFlashTimer > 0.0f && m_state != BossState::DEAD)
        color = COLOR_HIT_FLASH;

    VEC2 scale{ SCALE, SCALE };

    m_animator.Render(drawPosition, scale, color);
}

Boss::BossState Boss::GetBossState() const
{
    return m_state;
}

bool Boss::IsPhaseTwo() const
{
    return m_state != BossState::DEAD && m_isPhaseTwo;
}
