#pragma once

#include "Character.h"

// =================================
// 맵에 고정된 오브젝트의 기반 클래스
// - 체력과 피격 처리를 위해 Character를 상속 (공격 대상 수집에 그대로 포함됨)
// - 움직이지 않고 다른 캐릭터에게 밀리지 않음
// =================================

class WorldObject : public Character
{
public:
    WorldObject(
        const VEC2& position,
        int maxHealth
    );

    virtual ~WorldObject() = default;
};
