
#include "Player.h"
#include "MeleeSkill.h"
#include <memory>
#include <vector>
#include <cmath>

Player::Player(
    InputManager& inputManager,
    const AnimationManager& animationManager,
    EntityManager& entityManager
)
    : Character(
        { 640.0f, 360.0f },
        100,
        150.0f
    ),
    m_inputManager(inputManager),
    m_animator(animationManager),
    m_isAttacking(false),
    m_entityManager(entityManager)
{
    // 기본 공격 스킬 등록
    m_skillManager.AddSkill(
        std::make_unique<MeleeSkill>(
            10,     // 피해량
            0.5f,   // 쿨타임
            80.0f,  // 사거리
            60.0f   // 공격 폭
        )
    );

    m_animator.Play("idle_down");
}

static std::vector<Character*> GetTargets(
    const EntityManager& manager,
    const Character* caster
)
{
    std::vector<Character*> targets;

    for (const auto& entity : manager.GetEntities())
    {
        if (!entity || !entity->IsActive())
            continue;

        Character* character =
            dynamic_cast<Character*>(entity.get());

        if (character == nullptr ||
            character == caster)
            continue;

        targets.push_back(character);
    }

    return targets;
}

void Player::Update(float deltaTime)
{
    // 사망한 캐릭터는 업데이트하지 않음
    if (IsDead())
        return;

    m_skillManager.Update(deltaTime);

    // =================================
    // 1. 공격 중인 경우
    // =================================

    if (m_isAttacking)
    {
        m_animator.Update(deltaTime);

        if (m_animator.IsFinished())
        {
            m_isAttacking = false;
        }

        return;
    }

    // =================================
    // 2. 이동 입력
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
    // 3. 바라보는 방향 갱신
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
    // 4. 공격 입력
    // =================================

    if (m_inputManager.IsDown('J'))
    {
        auto targets = GetTargets(
            m_entityManager,
            this
        );

        if (m_skillManager.UseSkill(
            0,
            *this,
            targets))
        {
            m_isAttacking = true;

            m_animator.Play(
                "attack_" + m_facingDirection,
                false
            );

            m_animator.Update(deltaTime);

            return;
        }
    }

    // =================================
    // 5. 이동 및 애니메이션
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

        // Character에서 상속받은 위치와 이동 속도 사용
        m_position.x +=
            moveX * m_moveSpeed * deltaTime;

        m_position.y +=
            moveY * m_moveSpeed * deltaTime;

        m_animator.Play(
            "walk_" + m_facingDirection
        );
    }
    else
    {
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

    VEC2 scale{ 2.0f, 2.0f };

    m_animator.Render(m_position, scale);
}
