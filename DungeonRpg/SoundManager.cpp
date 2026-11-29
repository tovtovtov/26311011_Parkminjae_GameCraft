#include "SoundManager.h"
#include "glc2d.h"

SoundManager* SoundManager::s_instance = nullptr;

SoundManager::SoundManager()
{
    // 게임에는 SoundManager가 하나 (ResourceManager 소유)
    if (s_instance == nullptr)
        s_instance = this;
}

SoundManager::~SoundManager()
{
    ReleaseAll();

    if (s_instance == this)
        s_instance = nullptr;
}

std::string SoundManager::GetChannelName(
    const std::string& name,
    int channel)
{
    return name + "#" + std::to_string(channel);
}

int SoundManager::Load(
    const std::string& name,
    const std::string& path)
{
    auto iter = m_sounds.find(name);

    if (iter != m_sounds.end())
    {
        return iter->second;
    }

    int soundKey = g2_SoundLoad(path.c_str());

    if (soundKey < 0)
    {
        return -1;
    }

    m_sounds[name] = soundKey;

    return soundKey;
}

bool SoundManager::LoadChannels(
    const std::string& name,
    const std::string& path,
    int channelCount)
{
    if (channelCount <= 1)
        return Load(name, path) >= 0;

    // 이미 등록되어 있으면 그대로 사용
    if (m_channelCounts.find(name) != m_channelCounts.end())
        return true;

    for (int i = 0; i < channelCount; ++i)
    {
        if (Load(GetChannelName(name, i), path) < 0)
            return false;
    }

    m_channelCounts[name] = channelCount;
    m_nextChannels[name] = 0;

    return true;
}

int SoundManager::Get(const std::string& name) const
{
    // 채널 등록이면 첫 채널
    if (m_channelCounts.find(name) != m_channelCounts.end())
    {
        auto channel = m_sounds.find(GetChannelName(name, 0));

        return (channel != m_sounds.end()) ? channel->second : -1;
    }

    auto iter = m_sounds.find(name);

    if (iter == m_sounds.end())
    {
        return -1;
    }

    return iter->second;
}

void SoundManager::Play(const std::string& name, bool loop)
{
    int soundKey = -1;

    // 채널 등록: 다음 채널을 사용하고 순서를 넘김 (겹쳐 재생)
    auto countIter = m_channelCounts.find(name);

    if (countIter != m_channelCounts.end())
    {
        int& next = m_nextChannels[name];

        auto channel = m_sounds.find(GetChannelName(name, next));

        if (channel != m_sounds.end())
            soundKey = channel->second;

        next = (next + 1) % countIter->second;
    }
    else
    {
        soundKey = Get(name);
    }

    if (soundKey < 0)
    {
        return;
    }

    // 1회 재생은 처음부터 다시 (연속 타격 시 소리가 끊기지 않고 새로 시작)
    if (!loop)
        g2_SoundReset(soundKey);

    g2_SoundPlay(soundKey, loop);
}

void SoundManager::Stop(const std::string& name)
{
    auto countIter = m_channelCounts.find(name);

    if (countIter != m_channelCounts.end())
    {
        for (int i = 0; i < countIter->second; ++i)
        {
            auto channel = m_sounds.find(GetChannelName(name, i));

            if (channel != m_sounds.end())
                g2_SoundStop(channel->second);
        }

        return;
    }

    int soundKey = Get(name);

    if (soundKey < 0)
    {
        return;
    }

    g2_SoundStop(soundKey);
}

bool SoundManager::IsPlaying(const std::string& name) const
{
    auto countIter = m_channelCounts.find(name);

    if (countIter != m_channelCounts.end())
    {
        for (int i = 0; i < countIter->second; ++i)
        {
            auto channel = m_sounds.find(GetChannelName(name, i));

            if (channel != m_sounds.end() &&
                g2_SoundIsPlaying(channel->second))
            {
                return true;
            }
        }

        return false;
    }

    int soundKey = Get(name);

    return soundKey >= 0 && g2_SoundIsPlaying(soundKey);
}

void SoundManager::ReleaseAll()
{
    for (const auto& sound : m_sounds)
    {
        g2_SoundRelease(sound.second);
    }

    m_sounds.clear();
    m_channelCounts.clear();
    m_nextChannels.clear();
}

void SoundManager::PlayEffect(const std::string& name)
{
    if (s_instance != nullptr)
        s_instance->Play(name, false);
}

SoundManager* SoundManager::GetInstance()
{
    return s_instance;
}
