#include "CollisionManager.h"
#include "WorldObject.h"

#include <cmath>
#include <algorithm>

CollisionManager::CollisionManager()
    : m_tileSize(32)
{
}

bool CollisionManager::Build(
    const MapData& groundLayer,
    const MapData& collisionLayer,
    const MapData& roofLayer,
    const MapData& propsLayer,
    const std::vector<int>& blockingPropTiles,
    int wallHeight
)
{
    int width = groundLayer.GetWidth();
    int height = groundLayer.GetHeight();

    if (width <= 0 || height <= 0)
        return false;

    m_tileSize = groundLayer.GetTileSize();

    m_blockMap.Create(width, height, -1);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            bool blocked = false;

            // 바닥이 없으면 막힘
            if (groundLayer.GetTile(x, y) == -1)
                blocked = true;

            // 벽 앞면 등 윗면이 아닌 collision 타일
            if (collisionLayer.GetTile(x, y) != -1 &&
                roofLayer.GetTile(x, y) == -1)
            {
                blocked = true;
            }

            // 벽 윗면의 실제 바닥 위치 (윗면을 벽 높이만큼 아래로)
            if (roofLayer.GetTile(x, y - wallHeight) != -1)
                blocked = true;

            // 큰 장애물 소품 타일: 세로로 쌓인 장식은 맨 아래 칸만 막음
            // (바로 아래 타일도 장애물 타일이면 같은 장식의 윗부분 -> 통과)
            auto IsBlockingProp = [&](int tile)
                {
                    return tile >= 0 &&
                        std::find(
                            blockingPropTiles.begin(),
                            blockingPropTiles.end(),
                            tile) != blockingPropTiles.end();
                };

            if (IsBlockingProp(propsLayer.GetTile(x, y)) &&
                !IsBlockingProp(propsLayer.GetTile(x, y + 1)))
            {
                blocked = true;
            }

            if (blocked)
                m_blockMap.SetTile(x, y, 1);
        }
    }

    return true;
}

void CollisionManager::SetBlocked(int tileX, int tileY, bool blocked)
{
    m_blockMap.SetTile(tileX, tileY, blocked ? 1 : -1);
}

bool CollisionManager::IsBlockedTile(int tileX, int tileY) const
{
    if (tileX < 0 || tileY < 0 ||
        tileX >= m_blockMap.GetWidth() ||
        tileY >= m_blockMap.GetHeight())
    {
        return true;
    }

    return m_blockMap.GetTile(tileX, tileY) != -1;
}

bool CollisionManager::IsBlockedRect(
    float left,
    float top,
    float right,
    float bottom
) const
{
    // 경계에 딱 닿은 경우는 겹치지 않은 것으로 처리
    const float EPSILON = 0.01f;

    int startX = static_cast<int>(std::floor(left / m_tileSize));
    int startY = static_cast<int>(std::floor(top / m_tileSize));
    int endX = static_cast<int>(std::floor((right - EPSILON) / m_tileSize));
    int endY = static_cast<int>(std::floor((bottom - EPSILON) / m_tileSize));

    for (int y = startY; y <= endY; ++y)
    {
        for (int x = startX; x <= endX; ++x)
        {
            if (IsBlockedTile(x, y))
                return true;
        }
    }

    return false;
}

bool CollisionManager::CanPlace(
    const Character& character,
    const VEC2& position
) const
{
    const VEC2& offset = character.GetCollisionOffset();
    const VEC2& size = character.GetCollisionSize();

    float centerX = position.x + offset.x;
    float centerY = position.y + offset.y;

    return !IsBlockedRect(
        centerX - size.x * 0.5f,
        centerY - size.y * 0.5f,
        centerX + size.x * 0.5f,
        centerY + size.y * 0.5f
    );
}

VEC2 CollisionManager::MoveCharacter(
    Character& character,
    float deltaX,
    float deltaY
) const
{
    VEC2 start = character.GetPosition();
    VEC2 position = start;

    // 한 번에 타일 크기보다 크게 움직이면 벽을 통과할 수 있으므로 나눠서 이동
    float maxDelta = (std::max)(std::abs(deltaX), std::abs(deltaY));
    int steps = static_cast<int>(maxDelta / (m_tileSize * 0.5f)) + 1;

    float stepX = deltaX / steps;
    float stepY = deltaY / steps;

    for (int i = 0; i < steps; ++i)
    {
        // x축 이동
        if (stepX != 0.0f)
        {
            VEC2 next{ position.x + stepX, position.y };

            if (CanPlace(character, next))
                position = next;
        }

        // y축 이동
        if (stepY != 0.0f)
        {
            VEC2 next{ position.x, position.y + stepY };

            if (CanPlace(character, next))
                position = next;
        }
    }

    character.SetPosition(position);

    return VEC2{
        position.x - start.x,
        position.y - start.y
    };
}

void CollisionManager::ResolveCharacterOverlaps(
    const EntityManager& entityManager
) const
{
    // 밀어낼 수 있는 살아 있는 캐릭터 수집
    std::vector<Character*> characters;

    for (const auto& entity : entityManager.GetEntities())
    {
        if (!entity || !entity->IsActive())
            continue;

        Character* character =
            dynamic_cast<Character*>(entity.get());

        if (character == nullptr || character->IsDead())
            continue;

        // 고정 오브젝트는 타일 충돌로 처리
        if (dynamic_cast<WorldObject*>(character) != nullptr)
            continue;

        characters.push_back(character);
    }

    for (size_t i = 0; i < characters.size(); ++i)
    {
        for (size_t j = i + 1; j < characters.size(); ++j)
        {
            Character* a = characters[i];
            Character* b = characters[j];

            VEC2 footA = a->GetFootPosition();
            VEC2 footB = b->GetFootPosition();

            float dx = footB.x - footA.x;
            float dy = footB.y - footA.y;

            // 충돌 박스 가로 크기를 지름으로 하는 원으로 근사
            float minDistance =
                (a->GetCollisionSize().x + b->GetCollisionSize().x) * 0.5f;

            float distanceSq = dx * dx + dy * dy;

            if (distanceSq >= minDistance * minDistance)
                continue;

            float distance = std::sqrt(distanceSq);

            // 완전히 겹친 경우 임의 방향
            float nx = 1.0f;
            float ny = 0.0f;

            if (distance > 0.001f)
            {
                nx = dx / distance;
                ny = dy / distance;
            }

            float overlap = minDistance - distance;

            bool pushA = a->IsPushable();
            bool pushB = b->IsPushable();

            // 둘 다 밀리지 않는 캐릭터면 무시
            if (!pushA && !pushB)
                continue;

            // 한쪽만 밀리면 그쪽이 전부 밀려남 (보스 등 무거운 캐릭터)
            float pushAmountA = pushA ? (pushB ? overlap * 0.5f : overlap) : 0.0f;
            float pushAmountB = pushB ? (pushA ? overlap * 0.5f : overlap) : 0.0f;

            if (pushAmountA > 0.0f)
                MoveCharacter(*a, -nx * pushAmountA, -ny * pushAmountA);

            if (pushAmountB > 0.0f)
                MoveCharacter(*b, nx * pushAmountB, ny * pushAmountB);
        }
    }
}

const MapData& CollisionManager::GetBlockMap() const
{
    return m_blockMap;
}

int CollisionManager::GetTileSize() const
{
    return m_tileSize;
}

float CollisionManager::GetWorldWidth() const
{
    return static_cast<float>(m_blockMap.GetWidth() * m_tileSize);
}

float CollisionManager::GetWorldHeight() const
{
    return static_cast<float>(m_blockMap.GetHeight() * m_tileSize);
}
