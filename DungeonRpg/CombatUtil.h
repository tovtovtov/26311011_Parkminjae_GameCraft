#pragma once

#include "EntityManager.h"
#include "Character.h"

#include <vector>
#include <string>

// =================================
// 전투 공용 함수 (헤더 전용)
// =================================

// 공격 대상 후보 수집 (활성 상태의 Character 중 exclude 제외)
inline std::vector<Character*> CollectTargets(
    const EntityManager& manager,
    const Character* exclude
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
            character == exclude)
            continue;

        targets.push_back(character);
    }

    return targets;
}

// 방향 문자열을 단위 벡터로 변환
inline VEC2 DirectionToVector(const std::string& direction)
{
    if (direction == "up")
        return VEC2{ 0.0f, -1.0f };

    if (direction == "down")
        return VEC2{ 0.0f, 1.0f };

    if (direction == "left")
        return VEC2{ -1.0f, 0.0f };

    return VEC2{ 1.0f, 0.0f };
}
