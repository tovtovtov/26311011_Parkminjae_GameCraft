#pragma once

#include "TimeSystem.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "InputManager.h"

// =================================
// 게임 전체를 관리하는 최상위 클래스 (싱글톤 형태로 접근)
// - 엔진 초기화 / 창 생성 / 게임 루프 실행
// - 시간, 리소스, 씬, 입력 시스템 소유
// =================================

class App
{
private:
    // 현재 실행 중인 App (엔진 콜백에서 접근하기 위한 정적 포인터)
    static App* s_instance;

    // 초기화 완료 여부 (중복 종료 방지)
    bool m_isInitialized;

    // 게임 시스템
    TimeSystem m_timeSystem;            // 프레임 시간
    ResourceManager m_resourceManager;  // 텍스처 / 사운드 / 애니메이션
    SceneManager m_sceneManager;        // 현재 씬 관리
    InputManager m_inputManager;        // 키보드 / 마우스

private:
    // 엔진이 매 프레임 호출하는 콜백 (정적 함수 -> s_instance로 전달)
    static int FrameMoveCallback();
    static int RenderCallback();

    // 매 프레임 갱신 / 그리기
    void Update();
    void Render();

    // 게임에서 사용하는 모든 사운드 로드 (창 생성 후)
    void LoadSounds();

public:
    App();
    ~App();

    // 초기화 후 게임 루프 실행 (종료 코드 반환)
    int Run();

    // 엔진 / 창 / 첫 씬 초기화
    bool Init();

    // 씬 -> 리소스 -> 창 순서로 정리
    void Destroy();

    // 현재 App 접근
    static App& GetInstance()
    {
        return *s_instance;
    }

    // 프레임 시간
    TimeSystem& GetTimeSystem()
    {
        return m_timeSystem;
    }

    // 씬 전환 / 새 씬 생성에 필요한 시스템
    SceneManager& GetSceneManager()
    {
        return m_sceneManager;
    }

    // 리소스 관리자 (텍스처 / 사운드 / 애니메이션)
    ResourceManager& GetResourceManager()
    {
        return m_resourceManager;
    }

    // 입력 관리자
    InputManager& GetInputManager()
    {
        return m_inputManager;
    }
};
