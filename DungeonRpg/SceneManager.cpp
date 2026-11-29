#include "SceneManager.h"
#include "Scene.h"

SceneManager::SceneManager()
    : m_currentScene(nullptr),
    m_nextScene(nullptr)
{
}

SceneManager::~SceneManager()
{
    Destroy();
}

void SceneManager::ChangeScene(Scene* newScene)
{
    if (newScene == nullptr)
    {
        return;
    }

    // 기존 씬 종료 및 메모리 해제
    if (m_currentScene != nullptr)
    {
        m_currentScene->Destroy();

        delete m_currentScene;
        m_currentScene = nullptr;
    }

    // 새로운 씬 등록 및 초기화
    m_currentScene = newScene;
    m_currentScene->Init();
}

void SceneManager::RequestChangeScene(Scene* newScene)
{
    if (newScene == nullptr)
        return;

    // 이미 예약된 씬이 있으면 새 요청으로 대체
    if (m_nextScene != nullptr)
        delete m_nextScene;

    m_nextScene = newScene;
}

void SceneManager::Update()
{
    // 예약된 씬 교체 (이전 씬의 Update가 끝난 뒤에 처리)
    if (m_nextScene != nullptr)
    {
        Scene* nextScene = m_nextScene;
        m_nextScene = nullptr;

        ChangeScene(nextScene);
    }

    if (m_currentScene != nullptr)
    {
        m_currentScene->Update();
    }
}

void SceneManager::Render()
{
    if (m_currentScene != nullptr)
    {
        m_currentScene->Render();
    }
}

void SceneManager::Destroy()
{
    if (m_nextScene != nullptr)
    {
        delete m_nextScene;
        m_nextScene = nullptr;
    }

    if (m_currentScene != nullptr)
    {
        m_currentScene->Destroy();

        delete m_currentScene;
        m_currentScene = nullptr;
    }
}