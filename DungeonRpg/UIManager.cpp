#include "UIManager.h"
#include "InputManager.h"
#include "TextureManager.h"
#include "Player.h"
#include "Skill.h"
#include "Boss.h"

#include <cstdio>
#include <string>

namespace
{
    // =================================
    // 화면 / 창 배치
    // =================================

    const float SCREEN_WIDTH = 1280.0f;
    const float SCREEN_HEIGHT = 720.0f;

    const float PANEL_WIDTH = 560.0f;
    const float PANEL_HEIGHT = 470.0f;
    const float PANEL_X = (SCREEN_WIDTH - PANEL_WIDTH) * 0.5f;
    const float PANEL_Y = (SCREEN_HEIGHT - PANEL_HEIGHT) * 0.5f;

    const float ROW_HEIGHT = 38.0f;
    const float ROW_GAP = 44.0f;
    const float STAT_ROW_START_Y = PANEL_Y + 128.0f;
    const float SKILL_ROW_START_Y = PANEL_Y + 288.0f;

    // =================================
    // 색상 (ARGB)
    // =================================

    const DWORD COLOR_PANEL = 0xE6000000;       // 불투명도 90% 검정
    const DWORD COLOR_PANEL_LINE = 0xFF505050;
    const DWORD COLOR_HUD_BACK = 0x80000000;
    const DWORD COLOR_WHITE = 0xFFFFFFFF;
    const DWORD COLOR_GRAY = 0xFFAAAAAA;
    const DWORD COLOR_DARK = 0xFF3A3A3A;
    const DWORD COLOR_GOLD = 0xFFFFD34E;
    const DWORD COLOR_HOVER = 0x30FFFFFF;
    const DWORD COLOR_BUTTON = 0xFF2E7D32;
    const DWORD COLOR_BUTTON_HOVER = 0xFF43A047;
    const DWORD COLOR_BUTTON_OFF = 0xFF333333;
    const DWORD COLOR_EXP = 0xFFF2C14E;

    // =================================
    // 체력바 시트 (Health&Stamina, 첫 번째 가로 바)
    // =================================

    const RECT BAR_BORDER_RECT = { 95, 20, 145, 29 };   // 테두리 50 x 9
    const RECT BAR_FILL_RECT = { 97, 22, 143, 27 };     // 채우기 46 x 5
    const float BAR_FILL_OFFSET_X = 2.0f;               // 테두리 기준 채우기 위치
    const float BAR_FILL_OFFSET_Y = 2.0f;

    const float HP_BAR_SCALE_X = 5.0f;
    const float HP_BAR_SCALE_Y = 3.0f;
    const float EXP_BAR_SCALE_X = 5.0f;
    const float EXP_BAR_SCALE_Y = 2.0f;

    // 흰색 텍스처 크기
    const float WHITE_SIZE = 8.0f;

    // =================================
    // 능력치 창 행 구성
    // =================================

    struct RowInfo
    {
        const char* label;
        bool isStat;
        int index;      // StatType 또는 SkillSlot
    };

    const RowInfo ROWS[] =
    {
        { "공격력",   true,  Player::STAT_ATTACK },
        { "이동 속도", true,  Player::STAT_MOVE_SPEED },
        { "최대 체력", true,  Player::STAT_MAX_HEALTH },
        { "힐",       false, Player::SKILL_HEAL },
        { "무적",     false, Player::SKILL_INVINCIBLE },
        { "강화",     false, Player::SKILL_ENHANCE },
        { "필살기",   false, Player::SKILL_ULTIMATE }
    };

    const int ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);
    const int STAT_ROW_COUNT = 3;

    // =================================
    // 스킬 바 (화면 하단 중앙)
    // =================================

    const int SKILL_SLOT_COUNT = 4;
    const float SKILL_SLOT_SIZE = 64.0f;
    const float SKILL_SLOT_GAP = 16.0f;
    const float SKILL_BAR_Y = SCREEN_HEIGHT - SKILL_SLOT_SIZE - 28.0f;
    const float SKILL_READY_FLASH = 0.3f;

    // 슬롯 순서 = 아이콘 순서
    const int SKILL_SLOTS[SKILL_SLOT_COUNT] =
    {
        Player::SKILL_HEAL,
        Player::SKILL_INVINCIBLE,
        Player::SKILL_ENHANCE,
        Player::SKILL_ULTIMATE
    };

    const char* SKILL_KEYS[SKILL_SLOT_COUNT] =
    {
        "K+S", "K+A", "K+D", "K+W"
    };

    // =================================
    // 결과 창 배치
    // =================================

    const float RESULT_WIDTH = 640.0f;
    const float RESULT_HEIGHT = 380.0f;
    const float RESULT_X = (SCREEN_WIDTH - RESULT_WIDTH) * 0.5f;
    const float RESULT_Y = (SCREEN_HEIGHT - RESULT_HEIGHT) * 0.5f;

    const float RESULT_BUTTON_WIDTH = 200.0f;
    const float RESULT_BUTTON_HEIGHT = 52.0f;

    // =================================
    // 폰트 캐시 (씬이 바뀌어도 한 번만 생성)
    // =================================

    struct FontCache
    {
        bool initialized = false;
        int title = -1;
        int label = -1;
        int button = -1;
        int number = -1;
    };

    FontCache s_fonts;
}

UIManager::UIManager(InputManager& inputManager)
    : m_inputManager(inputManager),
    m_player(nullptr),
    m_boss(nullptr),
    m_bossTimer(0.0f),
    m_whiteTexture(-1),
    m_hpBackTexture(-1),
    m_hpFillTexture(-1),
    m_hpBorderTexture(-1),
    m_expBackTexture(-1),
    m_expBorderTexture(-1),
    m_titleFont(-1),
    m_labelFont(-1),
    m_buttonFont(-1),
    m_numberFont(-1),
    m_gameOverTexture(-1),
    m_gameClearTexture(-1),
    m_skillIconTexture(-1),
    m_readyFlashTimers{ 0.0f, 0.0f, 0.0f, 0.0f },
    m_wasOnCooldown{ false, false, false, false },
    m_isResultShown(false),
    m_isCleared(false),
    m_resultKills(0),
    m_resultScore(0),
    m_hoverResultButton(-1),
    m_resultAction(ResultAction::NONE),
    m_isWindowOpen(false),
    m_hoverRow(-1)
{
}

bool UIManager::Init(TextureManager& textureManager, Player* player)
{
    m_player = player;

    const std::string uiPath = "resource/ui/";
    const std::string barPath = uiPath + "Health&Stamina/";

    m_whiteTexture = textureManager.Load(
        "ui_white", uiPath + "white.png"
    );

    m_hpBackTexture = textureManager.Load(
        "ui_hp_back", barPath + "Red/BorderBG.png"
    );

    m_hpFillTexture = textureManager.Load(
        "ui_hp_fill", barPath + "Red/Colors.png"
    );

    m_hpBorderTexture = textureManager.Load(
        "ui_hp_border", barPath + "Red/Border.png"
    );

    m_expBackTexture = textureManager.Load(
        "ui_exp_back", barPath + "Silver/BorderBG.png"
    );

    m_expBorderTexture = textureManager.Load(
        "ui_exp_border", barPath + "Silver/Border.png"
    );

    m_gameOverTexture = textureManager.Load(
        "ui_result_gameover", uiPath + "result_gameover.png"
    );

    m_gameClearTexture = textureManager.Load(
        "ui_result_clear", uiPath + "result_clear.png"
    );

    m_skillIconTexture = textureManager.Load(
        "ui_skill_icons", uiPath + "skill_icons.png"
    );

    // 폰트는 처음 한 번만 생성하고 이후 씬에서는 재사용
    if (!s_fonts.initialized)
    {
        s_fonts.initialized = true;

        // 한글 폰트 (Windows 기본 맑은 고딕)
        s_fonts.title = g2_FontCreate("Malgun Gothic", TITLE_FONT_SIZE);
        s_fonts.label = g2_FontCreate("Malgun Gothic", LABEL_FONT_SIZE);
        s_fonts.button = g2_FontCreate("Malgun Gothic", BUTTON_FONT_SIZE);

        // 숫자용 픽셀 폰트 (영문 / 숫자만 지원), 실패하면 한글 폰트 사용
        g2_FontRegisterFile((uiPath + "font/Squares.ttf").c_str());
        s_fonts.number = g2_FontCreate("Squares", NUMBER_FONT_SIZE);

        if (s_fonts.number < 0)
            s_fonts.number = s_fonts.label;
    }

    m_titleFont = s_fonts.title;
    m_labelFont = s_fonts.label;
    m_buttonFont = s_fonts.button;
    m_numberFont = s_fonts.number;

    return m_whiteTexture >= 0;
}

// =================================
// 입력
// =================================

void UIManager::Update(float deltaTime)
{
    UpdateSkillFlash(deltaTime);

    // 결과 창이 떠 있으면 결과 버튼만 처리
    if (m_isResultShown)
    {
        m_isWindowOpen = false;
        m_hoverResultButton = -1;

        int mouseX = m_inputManager.GetMouseX();
        int mouseY = m_inputManager.GetMouseY();

        for (int i = 0; i < 2; ++i)
        {
            float x, y, width, height;
            GetResultButtonRect(i, x, y, width, height);

            if (IsInside(mouseX, mouseY, x, y, width, height))
                m_hoverResultButton = i;
        }

        if (m_hoverResultButton >= 0 && m_inputManager.IsMouseDown(0))
        {
            m_resultAction = (m_hoverResultButton == 0)
                ? ResultAction::RETRY
                : ResultAction::TITLE;
        }

        return;
    }

    // Tab: 능력치 창 열기 / 닫기
    if (m_inputManager.IsDown(VK_TAB))
    {
        m_isWindowOpen = !m_isWindowOpen;
    }

    // Esc: 닫기
    if (m_isWindowOpen && m_inputManager.IsDown(VK_ESCAPE))
    {
        m_isWindowOpen = false;
    }

    if (!m_isWindowOpen || m_player == nullptr)
    {
        m_hoverRow = -1;
        return;
    }

    m_hoverRow = GetRowAt(
        m_inputManager.GetMouseX(),
        m_inputManager.GetMouseY()
    );

    // 왼쪽 클릭: 해당 행 강화
    if (m_hoverRow >= 0 && m_inputManager.IsMouseDown(0))
    {
        UpgradeRow(m_hoverRow);
    }
}

bool UIManager::IsWindowOpen() const
{
    return m_isWindowOpen;
}

void UIManager::SetWindowOpen(bool open)
{
    m_isWindowOpen = open;
}

void UIManager::ShowResult(bool cleared, int kills, int score)
{
    m_isResultShown = true;
    m_isCleared = cleared;
    m_resultKills = kills;
    m_resultScore = score;

    m_isWindowOpen = false;
    m_resultAction = ResultAction::NONE;
}

bool UIManager::IsResultShown() const
{
    return m_isResultShown;
}

UIManager::ResultAction UIManager::ConsumeResultAction()
{
    ResultAction action = m_resultAction;
    m_resultAction = ResultAction::NONE;

    return action;
}

void UIManager::GetResultButtonRect(
    int index,
    float& x, float& y,
    float& width, float& height
) const
{
    width = RESULT_BUTTON_WIDTH;
    height = RESULT_BUTTON_HEIGHT;

    float gap = 40.0f;
    float totalWidth = width * 2.0f + gap;

    x = RESULT_X + (RESULT_WIDTH - totalWidth) * 0.5f + index * (width + gap);
    y = RESULT_Y + RESULT_HEIGHT - height - 36.0f;
}

void UIManager::RenderResult() const
{
    // 화면 전체를 살짝 어둡게
    DrawRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0x66000000);

    // 창 (불투명도 90% 검정)
    DrawRect(RESULT_X, RESULT_Y, RESULT_WIDTH, RESULT_HEIGHT, COLOR_PANEL);
    DrawFrame(RESULT_X, RESULT_Y, RESULT_WIDTH, RESULT_HEIGHT, COLOR_PANEL_LINE);

    float centerX = RESULT_X + RESULT_WIDTH * 0.5f;

    // GAME OVER / GAME CLEAR
    DrawImageCentered(
        m_isCleared ? m_gameClearTexture : m_gameOverTexture,
        centerX,
        RESULT_Y + 40.0f
    );

    // 처치 수 / 점수
    char text[96];

    std::snprintf(text, sizeof(text), "처치한 몬스터   %d", m_resultKills);
    DrawString(
        m_buttonFont,
        static_cast<int>(centerX - EstimateTextWidth(text, BUTTON_FONT_SIZE) * 0.5f),
        static_cast<int>(RESULT_Y + 160.0f),
        COLOR_WHITE, text
    );

    std::snprintf(text, sizeof(text), "점수   %d", m_resultScore);
    DrawString(
        m_titleFont,
        static_cast<int>(centerX - EstimateTextWidth(text, TITLE_FONT_SIZE) * 0.5f),
        static_cast<int>(RESULT_Y + 204.0f),
        COLOR_GOLD, text
    );

    // 버튼
    const char* labels[2] = { "다시 하기", "타이틀로" };

    for (int i = 0; i < 2; ++i)
    {
        float x, y, width, height;
        GetResultButtonRect(i, x, y, width, height);

        DrawButton(x, y, width, height, labels[i], m_hoverResultButton == i);
    }
}

void UIManager::SetBossTimer(float remainingSeconds)
{
    m_bossTimer = (remainingSeconds > 0.0f) ? remainingSeconds : 0.0f;
}

void UIManager::SetBoss(const Boss* boss)
{
    m_boss = boss;
}

void UIManager::SetPlayer(Player* player)
{
    m_player = player;

    if (m_player == nullptr)
    {
        m_isWindowOpen = false;
        m_hoverRow = -1;
    }
}

// =================================
// 그리기 도구
// =================================

void UIManager::DrawRect(
    float x, float y,
    float width, float height,
    DWORD color
) const
{
    if (m_whiteTexture < 0 || width <= 0.0f || height <= 0.0f)
        return;

    RECT source = { 0, 0, 8, 8 };

    VEC2 position{ x, y };
    VEC2 scale{ width / WHITE_SIZE, height / WHITE_SIZE };

    g2_Draw2D(
        m_whiteTexture,
        &source,
        &position,
        &scale,
        nullptr,
        0.0f,
        color
    );
}

void UIManager::DrawFrame(
    float x, float y,
    float width, float height,
    DWORD color
) const
{
    DrawRect(x, y, width, 1.0f, color);
    DrawRect(x, y + height - 1.0f, width, 1.0f, color);
    DrawRect(x, y, 1.0f, height, color);
    DrawRect(x + width - 1.0f, y, 1.0f, height, color);
}

void UIManager::DrawImage(
    int texture,
    const RECT& source,
    float x, float y,
    float scaleX, float scaleY
) const
{
    if (texture < 0)
        return;

    VEC2 position{ x, y };
    VEC2 scale{ scaleX, scaleY };

    g2_Draw2D(texture, &source, &position, &scale);
}

void UIManager::DrawString(
    int font,
    int x, int y,
    DWORD color,
    const char* text
) const
{
    if (font < 0 || text == nullptr)
        return;

    g2_FontDrawText(
        font,
        { static_cast<LONG>(x), static_cast<LONG>(y) },
        color,
        "%s",
        text
    );
}

void UIManager::DrawButton(
    float x, float y,
    float width, float height,
    const char* label,
    bool hovered,
    bool enabled
) const
{
    DWORD background = 0xCC1E1E1E;
    DWORD border = COLOR_PANEL_LINE;
    DWORD textColor = COLOR_WHITE;

    if (!enabled)
    {
        textColor = 0xFF777777;
    }
    else if (hovered)
    {
        background = 0xEE3A3A3A;
        border = COLOR_GOLD;
        textColor = COLOR_GOLD;
    }

    DrawRect(x, y, width, height, background);
    DrawFrame(x, y, width, height, border);

    float textWidth = EstimateTextWidth(label, BUTTON_FONT_SIZE);

    DrawString(
        m_buttonFont,
        static_cast<int>(x + (width - textWidth) * 0.5f),
        static_cast<int>(y + (height - BUTTON_FONT_SIZE * 1.0f) * 0.5f),
        textColor,
        label
    );
}

void UIManager::DrawImageCentered(
    int texture,
    float centerX, float top,
    float scale
) const
{
    if (texture < 0)
        return;

    int width = g2_TextureWidth(texture);
    int height = g2_TextureHeight(texture);

    if (width <= 0 || height <= 0)
        return;

    RECT source = { 0, 0, width, height };

    DrawImage(
        texture, source,
        centerX - width * scale * 0.5f, top,
        scale, scale
    );
}

float UIManager::EstimateTextWidth(const char* text, int fontSize)
{
    if (text == nullptr)
        return 0.0f;

    float width = 0.0f;

    for (const unsigned char* p =
        reinterpret_cast<const unsigned char*>(text); *p != 0; ++p)
    {
        if (*p >= 0x80)
        {
            // 한글 (CP949 2바이트)
            width += fontSize * 0.72f;

            if (*(p + 1) != 0)
                ++p;
        }
        else if (*p == ' ')
        {
            width += fontSize * 0.28f;
        }
        else
        {
            width += fontSize * 0.45f;
        }
    }

    return width;
}

bool UIManager::IsInside(
    int pointX, int pointY,
    float x, float y,
    float width, float height
)
{
    return pointX >= x && pointX < x + width &&
        pointY >= y && pointY < y + height;
}

int UIManager::GetTitleFont() const
{
    return m_titleFont;
}

int UIManager::GetLabelFont() const
{
    return m_labelFont;
}

int UIManager::GetButtonFont() const
{
    return m_buttonFont;
}

int UIManager::GetNumberFont() const
{
    return m_numberFont;
}

// =================================
// 렌더링
// =================================

void UIManager::Render() const
{
    if (m_player == nullptr)
        return;

    RenderHUD();

    RenderBossInfo();

    RenderSkillBar();

    if (m_isWindowOpen)
        RenderWindow();

    if (m_isResultShown)
        RenderResult();
}

// =================================
// HUD
// =================================

void UIManager::DrawHealthBar(float x, float y, float ratio) const
{
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    float fillX = x + BAR_FILL_OFFSET_X * HP_BAR_SCALE_X;
    float fillY = y + BAR_FILL_OFFSET_Y * HP_BAR_SCALE_Y;

    // 배경
    DrawImage(
        m_hpBackTexture, BAR_FILL_RECT,
        fillX, fillY, HP_BAR_SCALE_X, HP_BAR_SCALE_Y
    );

    // 채우기 (원본 영역을 비율만큼 잘라서 출력)
    RECT fill = BAR_FILL_RECT;
    fill.right = fill.left + static_cast<LONG>(
        (BAR_FILL_RECT.right - BAR_FILL_RECT.left) * ratio + 0.5f
        );

    if (fill.right > fill.left)
    {
        DrawImage(
            m_hpFillTexture, fill,
            fillX, fillY, HP_BAR_SCALE_X, HP_BAR_SCALE_Y
        );
    }

    // 테두리
    DrawImage(
        m_hpBorderTexture, BAR_BORDER_RECT,
        x, y, HP_BAR_SCALE_X, HP_BAR_SCALE_Y
    );
}

void UIManager::DrawExpBar(float x, float y, float ratio) const
{
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    float fillX = x + BAR_FILL_OFFSET_X * EXP_BAR_SCALE_X;
    float fillY = y + BAR_FILL_OFFSET_Y * EXP_BAR_SCALE_Y;

    float fillWidth =
        (BAR_FILL_RECT.right - BAR_FILL_RECT.left) * EXP_BAR_SCALE_X;

    float fillHeight =
        (BAR_FILL_RECT.bottom - BAR_FILL_RECT.top) * EXP_BAR_SCALE_Y;

    // 배경
    DrawImage(
        m_expBackTexture, BAR_FILL_RECT,
        fillX, fillY, EXP_BAR_SCALE_X, EXP_BAR_SCALE_Y
    );

    // 채우기 (금색 + 아래쪽 그림자)
    DrawRect(fillX, fillY, fillWidth * ratio, fillHeight, COLOR_EXP);
    DrawRect(
        fillX, fillY + fillHeight - EXP_BAR_SCALE_Y,
        fillWidth * ratio, EXP_BAR_SCALE_Y,
        0x50000000
    );

    // 테두리
    DrawImage(
        m_expBorderTexture, BAR_BORDER_RECT,
        x, y, EXP_BAR_SCALE_X, EXP_BAR_SCALE_Y
    );
}

void UIManager::RenderHUD() const
{
    const float hudX = 16.0f;
    const float hudY = 12.0f;

    int points = m_player->GetUpgradePoints();

    // 반투명 배경
    DrawRect(hudX - 6.0f, hudY - 4.0f, 280.0f, points > 0 ? 124.0f : 100.0f, COLOR_HUD_BACK);

    char text[64];

    // 레벨
    std::snprintf(text, sizeof(text), "LV %d", m_player->GetLevel());
    DrawString(m_numberFont, static_cast<int>(hudX), static_cast<int>(hudY), COLOR_GOLD, text);

    // 체력바
    float hpY = hudY + 26.0f;
    float hpRatio = (m_player->GetMaxHealth() > 0)
        ? static_cast<float>(m_player->GetHealth()) / m_player->GetMaxHealth()
        : 0.0f;

    DrawHealthBar(hudX, hpY, hpRatio);

    std::snprintf(
        text, sizeof(text), "HP %d / %d",
        m_player->GetHealth(), m_player->GetMaxHealth()
    );
    DrawString(m_numberFont, static_cast<int>(hudX + 16.0f), static_cast<int>(hpY + 6.0f), COLOR_WHITE, text);

    // 경험치바
    float expY = hpY + 34.0f;
    float expRatio = (m_player->GetExpToNext() > 0)
        ? static_cast<float>(m_player->GetExp()) / m_player->GetExpToNext()
        : 0.0f;

    DrawExpBar(hudX, expY, expRatio);

    std::snprintf(
        text, sizeof(text), "EXP %d / %d",
        m_player->GetExp(), m_player->GetExpToNext()
    );
    DrawString(m_numberFont, static_cast<int>(hudX + 16.0f), static_cast<int>(expY + 22.0f), COLOR_GRAY, text);

    // 보유 포인트 안내
    if (points > 0)
    {
        std::snprintf(text, sizeof(text), "강화 포인트 %d  [Tab]", points);
        DrawString(m_labelFont, static_cast<int>(hudX), static_cast<int>(expY + 44.0f), COLOR_GOLD, text);
    }
}

// =================================
// 스킬 바 (화면 하단 중앙)
// =================================

void UIManager::UpdateSkillFlash(float deltaTime)
{
    if (m_player == nullptr)
        return;

    for (int i = 0; i < SKILL_SLOT_COUNT; ++i)
    {
        if (m_readyFlashTimers[i] > 0.0f)
            m_readyFlashTimers[i] -= deltaTime;

        const Skill* skill =
            m_player->GetSkill(static_cast<Player::SkillSlot>(SKILL_SLOTS[i]));

        if (skill == nullptr)
            continue;

        bool onCooldown = !skill->IsReady();

        // 쿨타임이 막 끝난 순간 깜빡임 시작
        if (m_wasOnCooldown[i] && !onCooldown)
            m_readyFlashTimers[i] = SKILL_READY_FLASH;

        m_wasOnCooldown[i] = onCooldown;
    }
}

void UIManager::RenderSkillBar() const
{
    float totalWidth =
        SKILL_SLOT_SIZE * SKILL_SLOT_COUNT +
        SKILL_SLOT_GAP * (SKILL_SLOT_COUNT - 1);

    float startX = (SCREEN_WIDTH - totalWidth) * 0.5f;

    // 바 전체 배경
    DrawRect(
        startX - 12.0f, SKILL_BAR_Y - 30.0f,
        totalWidth + 24.0f, SKILL_SLOT_SIZE + 52.0f,
        COLOR_HUD_BACK
    );

    char text[32];

    for (int i = 0; i < SKILL_SLOT_COUNT; ++i)
    {
        const Skill* skill =
            m_player->GetSkill(static_cast<Player::SkillSlot>(SKILL_SLOTS[i]));

        if (skill == nullptr)
            continue;

        float x = startX + i * (SKILL_SLOT_SIZE + SKILL_SLOT_GAP);
        float y = SKILL_BAR_Y;

        bool running = skill->IsRunning();
        bool ready = skill->IsReady();

        // 키 표시 (슬롯 위)
        DrawString(
            m_labelFont,
            static_cast<int>(x + (SKILL_SLOT_SIZE -
                EstimateTextWidth(SKILL_KEYS[i], LABEL_FONT_SIZE)) * 0.5f),
            static_cast<int>(y - 26.0f),
            ready ? COLOR_GOLD : COLOR_GRAY,
            SKILL_KEYS[i]
        );

        // 슬롯 배경 + 아이콘
        DrawRect(x, y, SKILL_SLOT_SIZE, SKILL_SLOT_SIZE, 0xCC1E1E1E);

        RECT iconSource = {
            static_cast<LONG>(i * 64), 0,
            static_cast<LONG>(i * 64 + 64), 64
        };

        DrawImage(
            m_skillIconTexture, iconSource, x, y,
            SKILL_SLOT_SIZE / 64.0f, SKILL_SLOT_SIZE / 64.0f
        );

        // 쿨타임: 남은 비율만큼 위에서부터 어둡게 + 남은 초
        if (!ready && skill->GetCooldown() > 0.0f)
        {
            float ratio = skill->GetCooldownRemaining() / skill->GetCooldown();

            if (ratio > 1.0f)
                ratio = 1.0f;

            DrawRect(x, y, SKILL_SLOT_SIZE, SKILL_SLOT_SIZE * ratio, 0xB4000000);

            std::snprintf(
                text, sizeof(text), "%d",
                static_cast<int>(skill->GetCooldownRemaining() + 0.999f)
            );

            DrawString(
                m_titleFont,
                static_cast<int>(x + (SKILL_SLOT_SIZE -
                    EstimateTextWidth(text, TITLE_FONT_SIZE)) * 0.5f),
                static_cast<int>(y + (SKILL_SLOT_SIZE - TITLE_FONT_SIZE) * 0.5f),
                COLOR_WHITE, text
            );
        }

        // 준비 완료 깜빡임
        if (m_readyFlashTimers[i] > 0.0f)
        {
            int alpha = static_cast<int>(
                0x90 * (m_readyFlashTimers[i] / SKILL_READY_FLASH)
                );

            DrawRect(
                x, y, SKILL_SLOT_SIZE, SKILL_SLOT_SIZE,
                (static_cast<DWORD>(alpha) << 24) | 0x00FFFFFF
            );
        }

        // 테두리: 발동 중 금색, 준비 완료 밝은 회색, 쿨타임 어두운 회색
        DWORD frameColor = running ? COLOR_GOLD
            : (ready ? 0xFF8A8A8A : 0xFF404040);

        DrawFrame(x, y, SKILL_SLOT_SIZE, SKILL_SLOT_SIZE, frameColor);

        if (running)
            DrawFrame(x + 1.0f, y + 1.0f, SKILL_SLOT_SIZE - 2.0f, SKILL_SLOT_SIZE - 2.0f, frameColor);

        // 지속형 스킬 발동 중: 슬롯 아래 남은 지속시간 바
        if (running && skill->GetDuration() > 0.0f)
        {
            float durationRatio =
                skill->GetDurationRemaining() / skill->GetDuration();

            DrawRect(x, y + SKILL_SLOT_SIZE + 4.0f, SKILL_SLOT_SIZE, 5.0f, COLOR_DARK);
            DrawRect(
                x, y + SKILL_SLOT_SIZE + 4.0f,
                SKILL_SLOT_SIZE * durationRatio, 5.0f,
                COLOR_GOLD
            );
        }

        // 레벨 (슬롯 왼쪽 아래)
        std::snprintf(text, sizeof(text), "Lv%d", skill->GetLevel());

        DrawString(
            m_labelFont,
            static_cast<int>(x + 3.0f),
            static_cast<int>(y + SKILL_SLOT_SIZE - 20.0f),
            COLOR_WHITE, text
        );
    }
}

// =================================
// 보스 정보 (화면 상단 중앙)
// =================================

void UIManager::RenderBossInfo() const
{
    const float centerX = SCREEN_WIDTH * 0.5f;
    const float topY = 12.0f;

    char text[64];

    // 1. 보스 등장 전: 타이머
    if (m_boss == nullptr)
    {
        int seconds = static_cast<int>(m_bossTimer + 0.999f);

        DrawRect(centerX - 110.0f, topY - 4.0f, 220.0f, 56.0f, COLOR_HUD_BACK);

        const char* timerLabel = "보스 출현까지";

        DrawString(
            m_labelFont,
            static_cast<int>(centerX - EstimateTextWidth(timerLabel, LABEL_FONT_SIZE) * 0.5f),
            static_cast<int>(topY),
            COLOR_GRAY, timerLabel
        );

        std::snprintf(text, sizeof(text), "%02d : %02d", seconds / 60, seconds % 60);

        // 30초 이하는 붉은색
        DWORD timerColor = (seconds <= 30) ? 0xFFFF5050 : COLOR_WHITE;

        DrawString(
            m_numberFont,
            static_cast<int>(centerX - 36.0f), static_cast<int>(topY + 26.0f),
            timerColor, text
        );

        return;
    }

    // 2. 보스 처치
    if (m_boss->IsDead())
    {
        DrawRect(centerX - 150.0f, topY - 4.0f, 300.0f, 44.0f, COLOR_HUD_BACK);

        const char* clearText = "보스 처치!";

        DrawString(
            m_titleFont,
            static_cast<int>(centerX - EstimateTextWidth(clearText, TITLE_FONT_SIZE) * 0.5f),
            static_cast<int>(topY),
            COLOR_GOLD, clearText
        );

        return;
    }

    // 3. 보스 전투 중: 이름 + 체력바
    const float barScaleX = 10.0f;
    const float barScaleY = 3.0f;
    const float barWidth =
        (BAR_BORDER_RECT.right - BAR_BORDER_RECT.left) * barScaleX;

    float barX = centerX - barWidth * 0.5f;
    float barY = topY + 26.0f;

    DrawRect(barX - 10.0f, topY - 4.0f, barWidth + 20.0f, 66.0f, COLOR_HUD_BACK);

    DrawString(
        m_labelFont,
        static_cast<int>(barX), static_cast<int>(topY),
        m_boss->IsPhaseTwo() ? 0xFFFF5050 : COLOR_WHITE,
        m_boss->IsPhaseTwo() ? "DEMON SWORD  (분노)" : "DEMON SWORD"
    );

    float ratio = (m_boss->GetMaxHealth() > 0)
        ? static_cast<float>(m_boss->GetHealth()) / m_boss->GetMaxHealth()
        : 0.0f;

    // 배경 / 채우기 / 테두리
    float fillX = barX + BAR_FILL_OFFSET_X * barScaleX;
    float fillY = barY + BAR_FILL_OFFSET_Y * barScaleY;

    DrawImage(m_hpBackTexture, BAR_FILL_RECT, fillX, fillY, barScaleX, barScaleY);

    RECT fill = BAR_FILL_RECT;
    fill.right = fill.left + static_cast<LONG>(
        (BAR_FILL_RECT.right - BAR_FILL_RECT.left) * ratio + 0.5f
        );

    if (fill.right > fill.left)
        DrawImage(m_hpFillTexture, fill, fillX, fillY, barScaleX, barScaleY);

    DrawImage(m_hpBorderTexture, BAR_BORDER_RECT, barX, barY, barScaleX, barScaleY);

    std::snprintf(
        text, sizeof(text), "%d / %d",
        m_boss->GetHealth(), m_boss->GetMaxHealth()
    );

    DrawString(
        m_numberFont,
        static_cast<int>(centerX - 40.0f), static_cast<int>(barY + 6.0f),
        COLOR_WHITE, text
    );
}

// =================================
// 능력치 창
// =================================

void UIManager::GetRowRect(
    int row,
    float& x, float& y,
    float& width, float& height
) const
{
    x = PANEL_X + 20.0f;
    width = PANEL_WIDTH - 40.0f;
    height = ROW_HEIGHT;

    if (row < STAT_ROW_COUNT)
        y = STAT_ROW_START_Y + ROW_GAP * row;
    else
        y = SKILL_ROW_START_Y + ROW_GAP * (row - STAT_ROW_COUNT);
}

int UIManager::GetRowAt(int mouseX, int mouseY) const
{
    for (int row = 0; row < ROW_COUNT; ++row)
    {
        float x, y, width, height;
        GetRowRect(row, x, y, width, height);

        if (mouseX >= x && mouseX < x + width &&
            mouseY >= y && mouseY < y + height)
        {
            return row;
        }
    }

    return -1;
}

bool UIManager::CanUpgradeRow(int row) const
{
    if (m_player == nullptr || row < 0 || row >= ROW_COUNT)
        return false;

    const RowInfo& info = ROWS[row];

    if (info.isStat)
        return m_player->CanUpgradeStat(static_cast<Player::StatType>(info.index));

    return m_player->CanUpgradeSkill(static_cast<Player::SkillSlot>(info.index));
}

void UIManager::UpgradeRow(int row)
{
    if (!CanUpgradeRow(row))
        return;

    const RowInfo& info = ROWS[row];

    if (info.isStat)
        m_player->UpgradeStat(static_cast<Player::StatType>(info.index));
    else
        m_player->UpgradeSkill(static_cast<Player::SkillSlot>(info.index));
}

void UIManager::RenderRow(int row) const
{
    const RowInfo& info = ROWS[row];

    float x, y, width, height;
    GetRowRect(row, x, y, width, height);

    bool hovered = (row == m_hoverRow);
    bool canUpgrade = CanUpgradeRow(row);

    if (hovered)
        DrawRect(x, y, width, height, COLOR_HOVER);

    // 현재 값과 레벨
    char value[64] = "";
    int level = 1;
    int maxLevel = Player::GetMaxUpgradeLevel();

    if (info.isStat)
    {
        Player::StatType stat = static_cast<Player::StatType>(info.index);
        level = m_player->GetStatLevel(stat);

        switch (stat)
        {
        case Player::STAT_ATTACK:
            std::snprintf(value, sizeof(value), "%d", m_player->GetAttackDamage());
            break;

        case Player::STAT_MOVE_SPEED:
            std::snprintf(value, sizeof(value), "%.0f", m_player->GetMoveSpeed());
            break;

        case Player::STAT_MAX_HEALTH:
            std::snprintf(value, sizeof(value), "%d", m_player->GetMaxHealth());
            break;

        default:
            break;
        }
    }
    else
    {
        const Skill* skill =
            m_player->GetSkill(static_cast<Player::SkillSlot>(info.index));

        if (skill != nullptr)
        {
            level = skill->GetLevel();
            maxLevel = skill->GetMaxLevel();

            std::snprintf(value, sizeof(value), "%s", skill->GetEffectText().c_str());
        }
    }

    int textY = static_cast<int>(y + 8.0f);

    DrawString(m_labelFont, static_cast<int>(x + 16.0f), textY, COLOR_WHITE, info.label);
    DrawString(m_labelFont, static_cast<int>(x + 140.0f), textY, COLOR_GRAY, value);

    // 레벨 칸 (채워진 칸 = 현재 레벨)
    const float pipSize = 14.0f;
    const float pipGap = 6.0f;
    float pipX = x + 290.0f;
    float pipY = y + (height - pipSize) * 0.5f;

    for (int i = 0; i < maxLevel; ++i)
    {
        DrawRect(
            pipX + i * (pipSize + pipGap), pipY,
            pipSize, pipSize,
            (i < level) ? COLOR_GOLD : COLOR_DARK
        );
    }

    char levelText[32];
    std::snprintf(levelText, sizeof(levelText), "Lv %d", level);

    DrawString(
        m_labelFont,
        static_cast<int>(pipX + maxLevel * (pipSize + pipGap) + 6.0f),
        textY,
        (level >= maxLevel) ? COLOR_GOLD : COLOR_GRAY,
        levelText
    );

    // + 버튼
    const float buttonWidth = 40.0f;
    const float buttonHeight = 28.0f;
    float buttonX = x + width - buttonWidth - 8.0f;
    float buttonY = y + (height - buttonHeight) * 0.5f;

    DWORD buttonColor = COLOR_BUTTON_OFF;

    if (canUpgrade)
        buttonColor = hovered ? COLOR_BUTTON_HOVER : COLOR_BUTTON;

    DrawRect(buttonX, buttonY, buttonWidth, buttonHeight, buttonColor);

    DrawString(
        m_labelFont,
        static_cast<int>(buttonX + 14.0f),
        static_cast<int>(buttonY + 2.0f),
        canUpgrade ? COLOR_WHITE : 0xFF777777,
        "+"
    );
}

void UIManager::RenderWindow() const
{
    // 배경 (불투명도 90% 검정) + 테두리
    DrawRect(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, COLOR_PANEL);
    DrawFrame(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, COLOR_PANEL_LINE);

    int left = static_cast<int>(PANEL_X + 24.0f);

    // 제목
    DrawString(m_titleFont, left, static_cast<int>(PANEL_Y + 16.0f), COLOR_WHITE, "능력치 강화");
    DrawString(
        m_labelFont,
        static_cast<int>(PANEL_X + PANEL_WIDTH - 150.0f),
        static_cast<int>(PANEL_Y + 24.0f),
        COLOR_GRAY,
        "Tab / Esc 닫기"
    );

    // 레벨 / 경험치 / 포인트
    char text[96];

    std::snprintf(
        text, sizeof(text), "레벨 %d    경험치 %d / %d",
        m_player->GetLevel(), m_player->GetExp(), m_player->GetExpToNext()
    );
    DrawString(m_labelFont, left, static_cast<int>(PANEL_Y + 60.0f), COLOR_GRAY, text);

    std::snprintf(text, sizeof(text), "강화 포인트 %d", m_player->GetUpgradePoints());
    DrawString(
        m_labelFont,
        static_cast<int>(PANEL_X + PANEL_WIDTH - 150.0f),
        static_cast<int>(PANEL_Y + 60.0f),
        COLOR_GOLD,
        text
    );

    // 구분선
    DrawRect(PANEL_X + 20.0f, PANEL_Y + 92.0f, PANEL_WIDTH - 40.0f, 1.0f, COLOR_PANEL_LINE);

    // 능력치 / 스킬 제목
    DrawString(m_labelFont, left, static_cast<int>(STAT_ROW_START_Y - 28.0f), COLOR_GOLD, "능력치");
    DrawString(m_labelFont, left, static_cast<int>(SKILL_ROW_START_Y - 28.0f), COLOR_GOLD, "스킬");

    for (int row = 0; row < ROW_COUNT; ++row)
    {
        RenderRow(row);
    }
}
