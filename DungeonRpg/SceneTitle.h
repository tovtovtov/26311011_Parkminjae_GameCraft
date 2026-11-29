#pragma once

#include "Scene.h"
#include "ResourceManager.h"
#include "InputManager.h"
#include "UIManager.h"

// =================================
// 시작 화면
// - 배경: 맵 전체 이미지가 창을 가득 채우고 천천히 위아래로 이동
// - 중앙: 보스 한 프레임 + "DUNGEON RPG" 제목
// - 버튼: 게임 시작 / 조작 키 / 종료
// =================================

class SceneTitle : public Scene
{
private:
    // 공용 시스템 (App 소유)
    ResourceManager& m_resourceManager;
    InputManager& m_inputManager;

    // 그리기 도구 (버튼, 글자, 사각형)
    UIManager m_uiManager;

    // 텍스처
    int m_backgroundTexture;
    int m_logoTexture;
    int m_bossTexture;

    // 경과 시간 (배경 이동)
    float m_elapsedTime;

    // 마우스가 올라간 버튼 (-1: 없음)
    int m_hoverButton;

    // 조작 키 설명 창 표시 여부 / 열린 시각 (여는 클릭으로 바로 닫히지 않게)
    bool m_isControlsOpen;
    float m_controlsOpenedTime;

private:
    // 버튼 영역 (0: 게임 시작, 1: 조작 키, 2: 종료)
    void GetButtonRect(
        int index,
        float& x, float& y,
        float& width, float& height
    ) const;

    // 버튼 클릭 처리
    void OnButtonClicked(int index);

    // 조작 키 설명 창 그리기
    void RenderControls() const;

public:
    SceneTitle(
        ResourceManager& resourceManager,
        InputManager& inputManager
    );

    ~SceneTitle() override;

    void Init() override;
    void Update() override;
    void Render() override;
    void Destroy() override;
};
