#pragma once

#include <string>
#include <unordered_map>
#include "AnimationClip.h"
#include <utility>

// =================================
// 애니메이션 클립 저장소: 스프라이트 시트의 한 줄을 이름 있는 클립으로 등록
// =================================

class AnimationManager
{
private:
    // 애니메이션 이름 -> 클립
    std::unordered_map<std::string, AnimationClip> m_animations;

public:
    ~AnimationManager();

    // 캐릭터 시트 등록 (최대 6열 x 16행, row번째 줄의 frameCount 프레임)
    bool AddFromRow(
        const std::string& name,
        int textureKey,
        int row,
        int frameCount,
        float frameDuration,
        int width,
        int height
    );

    // 가로 한 줄 스프라이트 시트 등록 (열 개수 제한 없음, 이펙트 / 보스용)
    bool AddFromStrip(
        const std::string& name,
        int textureKey,
        int frameCount,
        float frameDuration,
        int width,
        int height,
        int row = 0
    );

    // 이름으로 클립 조회 (없으면 nullptr)
    const AnimationClip* Get(const std::string& name) const;

    // 모든 클립 삭제
    void ReleaseAll();
};
