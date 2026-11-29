#pragma once

#include <string>
#include <unordered_map>

// =================================
// 사운드 관리: 이름으로 등록 / 재생 / 정지
// - 같은 소리를 빠르게 겹쳐 재생해야 하면 채널 여러 개로 등록 (LoadChannels)
// - 어디서든 효과음을 재생할 수 있도록 정적 함수 PlayEffect 제공
// =================================

class SoundManager
{
private:
    // 현재 사용 중인 SoundManager (PlayEffect에서 사용)
    static SoundManager* s_instance;

    // 리소스 이름 -> 엔진에서 반환한 사운드 번호
    std::unordered_map<std::string, int> m_sounds;

    // 채널로 등록한 소리: 이름 -> 채널 수 / 다음에 재생할 채널
    std::unordered_map<std::string, int> m_channelCounts;
    std::unordered_map<std::string, int> m_nextChannels;

private:
    // 채널 번호가 붙은 내부 이름 (예: explosion#2)
    static std::string GetChannelName(const std::string& name, int channel);

public:
    SoundManager();
    ~SoundManager();

    // 사운드 로딩 (이미 있으면 기존 번호 반환, 실패 시 -1)
    int Load(const std::string& name, const std::string& path);

    // 같은 파일을 channelCount개 불러서 겹쳐 재생할 수 있게 등록
    bool LoadChannels(
        const std::string& name,
        const std::string& path,
        int channelCount
    );

    // 사운드 번호 반환 (채널 등록이면 첫 채널, 없으면 -1)
    int Get(const std::string& name) const;

    // 재생 (loop: 반복 여부)
    // 1회 재생은 처음부터 다시 재생, 채널 등록이면 채널을 번갈아 사용
    void Play(const std::string& name, bool loop = false);

    // 정지 (채널 등록이면 모든 채널)
    void Stop(const std::string& name);

    // 재생 중인지 (채널 중 하나라도 재생 중이면 true)
    bool IsPlaying(const std::string& name) const;

    // 모든 사운드 해제
    void ReleaseAll();

    // 어디서든 효과음 1회 재생 (SoundManager가 없으면 무시)
    static void PlayEffect(const std::string& name);

    // 현재 SoundManager
    static SoundManager* GetInstance();
};
