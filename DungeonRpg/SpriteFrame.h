#pragma once
#include "glc2d.h"

// =================================
// 스프라이트 프레임 하나: 텍스처 안의 영역과 표시 시간
// =================================

class SpriteFrame
{
private:
    // 텍스처에서 잘라낼 영역 (left, top, right, bottom)
    RECT m_srcRect;

    // 이 프레임을 보여줄 시간 (초)
    float m_duration;

public:
    SpriteFrame(const RECT& srcRect, float duration);

    // 잘라낼 영역 / 표시 시간
    const RECT& GetSrcRect() const;
    float GetDuration() const;
};
