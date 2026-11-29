#pragma once

class Scene;

// =================================
// 현재 씬 관리 (소유 / 교체 / 갱신 / 그리기)
// =================================

class SceneManager
{
private:
    // 현재 씬 (SceneManager가 소유, 교체 시 delete)
    Scene* m_currentScene;

    // 다음 Update에서 교체할 씬 (씬 내부에서 전환을 요청할 때 사용)
    Scene* m_nextScene;

public:
    SceneManager();
    ~SceneManager();

    // 현재 씬 즉시 교체 (씬 외부에서 호출)
    void ChangeScene(Scene* newScene);

    // 씬 교체 예약 (씬의 Update 안에서 호출해도 안전)
    // 다음 Update 시작 시 현재 씬을 정리하고 교체
    void RequestChangeScene(Scene* newScene);

    // 현재 씬 업데이트
    void Update();

    // 현재 씬 렌더링
    void Render();

    // 현재 씬 종료
    void Destroy();
};
