#pragma once

#include <string>
#include <unordered_map>

// =================================
// 텍스처 관리: 이름으로 등록하고 같은 이름은 다시 불러오지 않음 (캐시)
// =================================

class TextureManager
{
private:
    // 리소스 이름 -> 엔진에서 반환한 텍스처 번호
    std::unordered_map<std::string, int> m_textures;

public:
    ~TextureManager();

    // 텍스처 로딩 (이미 있으면 기존 번호 반환, 실패 시 -1)
    int Load(const std::string& name, const std::string& path);

    // 텍스처 번호 반환 (없으면 -1)
    int Get(const std::string& name) const;

    // 모든 텍스처 해제
    void ReleaseAll();
};
