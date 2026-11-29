#pragma once

#include "TextureManager.h"
#include "SoundManager.h"
#include "AnimationManager.h"

// =================================
// 리소스 관리자 묶음 (텍스처 / 사운드 / 애니메이션)
// 씬이 바뀌어도 유지되어 같은 리소스를 다시 불러오지 않음
// =================================

class ResourceManager
{
private:
    TextureManager m_textureManager;        // 이미지
    SoundManager m_soundManager;            // 사운드
    AnimationManager m_animationManager;    // 애니메이션 클립

public:
    // 각 관리자 접근
    TextureManager& GetTextureManager();
    SoundManager& GetSoundManager();
    AnimationManager& GetAnimationManager();

    // 모든 리소스 해제 (게임 종료 시)
    void ReleaseAll();
};
