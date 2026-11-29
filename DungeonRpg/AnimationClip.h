#pragma once

#include <vector>
#include "SpriteFrame.h"

// =================================
// 애니메이션 클립: 하나의 텍스처에서 잘라낸 프레임 목록
// =================================

class AnimationClip
{
private:
    // 사용할 텍스처 번호
    int m_textureKey;

    // 프레임 목록 (재생 순서)
    std::vector<SpriteFrame> m_frames;

public:
    AnimationClip(int textureKey);

    // 프레임 추가
    void AddFrame(const SpriteFrame& frame);

    // 텍스처 번호 / 프레임 수 / index번째 프레임
    int GetTextureKey() const;
    int GetFrameCount() const;
    const SpriteFrame& GetFrame(int index) const;
};
