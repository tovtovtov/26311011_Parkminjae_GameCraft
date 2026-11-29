#include "SceneTitle.h"
#include "SceneGamePlay.h"
#include "App.h"
#include "glc2d.h"

#include <cmath>

namespace
{
    const float SCREEN_WIDTH = 1280.0f;
    const float SCREEN_HEIGHT = 720.0f;

    // 배경 맵 이미지 (1280 x 1280): 위아래로 천천히 이동
    const float BACKGROUND_SIZE = 1280.0f;
    const float BACKGROUND_PAN_SPEED = 0.15f;

    // 보스 한 프레임 (Boss_Right.png idle 첫 프레임, 128x64)
    const RECT BOSS_FRAME = { 0, 0, 128, 64 };
    const float BOSS_SCALE = 6.0f;
    const float BOSS_BODY_X = 31.0f;
    const float BOSS_FOOT_Y = 50.0f;

    // 버튼
    const int BUTTON_COUNT = 3;
    const float BUTTON_WIDTH = 260.0f;
    const float BUTTON_HEIGHT = 52.0f;
    const float BUTTON_START_Y = 470.0f;
    const float BUTTON_GAP = 66.0f;

    const char* BUTTON_LABELS[BUTTON_COUNT] =
    {
        "게임 시작",
        "조작 키",
        "종료"
    };

    // 조작 키 창
    const float CONTROLS_WIDTH = 560.0f;
    const float CONTROLS_HEIGHT = 490.0f;
    const float CONTROLS_X = (SCREEN_WIDTH - CONTROLS_WIDTH) * 0.5f;
    const float CONTROLS_Y = (SCREEN_HEIGHT - CONTROLS_HEIGHT) * 0.5f;

    const char* CONTROL_LINES[][2] =
    {
        { "이동",           "W  A  S  D" },
        { "기본 공격",      "J" },
        { "힐",             "K + S" },
        { "무적",           "K + A" },
        { "공격 강화",      "K + D" },
        { "필살기",         "K + W" },
        { "능력치 창",      "Tab" },
        { "보스 즉시 등장 (테스트)", "F1" },
        { "최대 레벨 (테스트)",     "F2" },
        { "닫기",           "Esc / 클릭" }
    };

    const int CONTROL_LINE_COUNT =
        sizeof(CONTROL_LINES) / sizeof(CONTROL_LINES[0]);
}

SceneTitle::SceneTitle(
    ResourceManager& resourceManager,
    InputManager& inputManager
)
    : m_resourceManager(resourceManager),
    m_inputManager(inputManager),
    m_uiManager(inputManager),
    m_backgroundTexture(-1),
    m_logoTexture(-1),
    m_bossTexture(-1),
    m_elapsedTime(0.0f),
    m_hoverButton(-1),
    m_isControlsOpen(false),
    m_controlsOpenedTime(0.0f)
{
}

SceneTitle::~SceneTitle()
{
    Destroy();
}

void SceneTitle::Init()
{
    auto& textureManager = m_resourceManager.GetTextureManager();

    m_backgroundTexture = textureManager.Load(
        "title_background", "resource/ui/title_bg.png"
    );

    m_logoTexture = textureManager.Load(
        "title_logo", "resource/ui/title_logo.png"
    );

    // 게임 씬과 같은 이름으로 등록 (캐시 공유)
    m_bossTexture = textureManager.Load(
        "boss_right", "resource/character/boss/Demon_sword/Boss_Right.png"
    );

    // 그리기 도구 / 폰트 준비 (플레이어 없음)
    m_uiManager.Init(textureManager, nullptr);

    // 배경 음악 (결과 창에서 멈췄으면 다시 시작)
    SoundManager& sound = m_resourceManager.GetSoundManager();

    if (!sound.IsPlaying("bgm"))
        sound.Play("bgm", true);

    m_elapsedTime = 0.0f;
    m_hoverButton = -1;
    m_isControlsOpen = false;
}

// =================================
// 입력
// =================================

void SceneTitle::GetButtonRect(
    int index,
    float& x, float& y,
    float& width, float& height
) const
{
    width = BUTTON_WIDTH;
    height = BUTTON_HEIGHT;

    x = (SCREEN_WIDTH - width) * 0.5f;
    y = BUTTON_START_Y + BUTTON_GAP * index;
}

void SceneTitle::OnButtonClicked(int index)
{
    switch (index)
    {
    case 0:
        // 게임 시작 (현재 씬 Update가 끝난 뒤 교체)
        App::GetInstance().GetSceneManager().RequestChangeScene(
            new SceneGamePlay(m_resourceManager, m_inputManager)
        );
        break;

    case 1:
        m_isControlsOpen = true;
        m_controlsOpenedTime = m_elapsedTime;
        break;

    case 2:
        // 종료: 창 닫기 메시지 -> 게임 루프 종료
        PostMessage(g2_GetHwnd(), WM_CLOSE, 0, 0);
        break;

    default:
        break;
    }
}

void SceneTitle::Update()
{
    float deltaTime =
        App::GetInstance().GetTimeSystem().GetDeltaTime();

    m_elapsedTime += deltaTime;

    // 조작 키 창: 클릭 / Esc로 닫기
    if (m_isControlsOpen)
    {
        bool canClose = (m_elapsedTime - m_controlsOpenedTime) > 0.2f;

        if (m_inputManager.IsDown(VK_ESCAPE) ||
            (canClose && m_inputManager.IsMouseDown(0)))
        {
            m_isControlsOpen = false;
        }

        m_hoverButton = -1;
        return;
    }

    // Enter: 게임 시작
    if (m_inputManager.IsDown(VK_RETURN))
    {
        OnButtonClicked(0);
        return;
    }

    int mouseX = m_inputManager.GetMouseX();
    int mouseY = m_inputManager.GetMouseY();

    m_hoverButton = -1;

    for (int i = 0; i < BUTTON_COUNT; ++i)
    {
        float x, y, width, height;
        GetButtonRect(i, x, y, width, height);

        if (UIManager::IsInside(mouseX, mouseY, x, y, width, height))
            m_hoverButton = i;
    }

    if (m_hoverButton >= 0 && m_inputManager.IsMouseDown(0))
    {
        OnButtonClicked(m_hoverButton);
    }
}

// =================================
// 렌더링
// =================================

void SceneTitle::Render()
{
    // 1. 배경: 창 너비에 맞춘 맵 전체 이미지, 위아래로 천천히 이동
    float panRange = BACKGROUND_SIZE - SCREEN_HEIGHT;
    float panY = -panRange * 0.5f *
        (1.0f + std::sin(m_elapsedTime * BACKGROUND_PAN_SPEED));

    RECT backgroundSource = {
        0, 0,
        static_cast<LONG>(BACKGROUND_SIZE),
        static_cast<LONG>(BACKGROUND_SIZE)
    };

    m_uiManager.DrawImage(
        m_backgroundTexture, backgroundSource,
        0.0f, panY,
        SCREEN_WIDTH / BACKGROUND_SIZE, SCREEN_WIDTH / BACKGROUND_SIZE
    );

    // 배경을 어둡게
    m_uiManager.DrawRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0x88000000);

    // 2. 보스 한 프레임 (화면 중앙)
    float bossFootX = SCREEN_WIDTH * 0.5f;
    float bossFootY = 440.0f;

    m_uiManager.DrawImage(
        m_bossTexture, BOSS_FRAME,
        bossFootX - BOSS_BODY_X * BOSS_SCALE,
        bossFootY - BOSS_FOOT_Y * BOSS_SCALE,
        BOSS_SCALE, BOSS_SCALE
    );

    // 3. 제목
    m_uiManager.DrawImageCentered(m_logoTexture, SCREEN_WIDTH * 0.5f, 60.0f);

    // 4. 버튼
    for (int i = 0; i < BUTTON_COUNT; ++i)
    {
        float x, y, width, height;
        GetButtonRect(i, x, y, width, height);

        m_uiManager.DrawButton(
            x, y, width, height,
            BUTTON_LABELS[i],
            i == m_hoverButton
        );
    }

    // 5. 조작 키 설명
    if (m_isControlsOpen)
        RenderControls();
}

void SceneTitle::RenderControls() const
{
    m_uiManager.DrawRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0x66000000);

    // 불투명도 90% 검정 창
    m_uiManager.DrawRect(CONTROLS_X, CONTROLS_Y, CONTROLS_WIDTH, CONTROLS_HEIGHT, 0xE6000000);
    m_uiManager.DrawFrame(CONTROLS_X, CONTROLS_Y, CONTROLS_WIDTH, CONTROLS_HEIGHT, 0xFF505050);

    const char* title = "조작 키";

    m_uiManager.DrawString(
        m_uiManager.GetTitleFont(),
        static_cast<int>(SCREEN_WIDTH * 0.5f -
            UIManager::EstimateTextWidth(title, UIManager::TITLE_FONT_SIZE) * 0.5f),
        static_cast<int>(CONTROLS_Y + 20.0f),
        0xFFFFFFFF, title
    );

    m_uiManager.DrawRect(
        CONTROLS_X + 20.0f, CONTROLS_Y + 66.0f,
        CONTROLS_WIDTH - 40.0f, 1.0f, 0xFF505050
    );

    for (int i = 0; i < CONTROL_LINE_COUNT; ++i)
    {
        int y = static_cast<int>(CONTROLS_Y + 84.0f + i * 36.0f);

        m_uiManager.DrawString(
            m_uiManager.GetLabelFont(),
            static_cast<int>(CONTROLS_X + 70.0f), y,
            0xFFAAAAAA, CONTROL_LINES[i][0]
        );

        m_uiManager.DrawString(
            m_uiManager.GetLabelFont(),
            static_cast<int>(CONTROLS_X + 300.0f), y,
            0xFFFFD34E, CONTROL_LINES[i][1]
        );
    }
}

void SceneTitle::Destroy()
{
    // 텍스처는 ResourceManager가 관리 (다른 씬에서 재사용)
}
