#include "WorldObject.h"

WorldObject::WorldObject(
    const VEC2& position,
    int maxHealth
)
    : Character(
        position,
        maxHealth,
        0.0f
    )
{
    // 고정 오브젝트는 캐릭터 간 밀어내기에서 제외
    SetPushable(false);
}
