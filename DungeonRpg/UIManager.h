#pragma once

#include "glc2d.h"

class InputManager;
class TextureManager;
class Player;
class Boss;

// =================================
// UI 관리
// - HUD (좌상단): 레벨, 체력바, 경험치바, 보유 강화 포인트
// - 능력치 창 (Tab): 능력치 / 스킬 레벨과 강화 포인트 표시, 클릭으로 강화
//   창이 열려 있는 동안 씬은 게임을 일시정지
// - 결과 창: GAME OVER / GAME CLEAR, 처치 수와 점수, 다시 하기 / 타이틀
// - 다른 씬(타이틀)에서도 쓸 수 있는 그리기 도구 (사각형, 글자, 버튼)
// 화면 좌표로 그리므로 카메라의 영향을 받지 않음
// =================================

class UIManager
{
public:
    // 결과 창 버튼 선택
    enum class ResultAction
    {
        NONE,
        RETRY,      // 다시 하기
        TITLE       // 타이틀로
    };

    // 폰트 크기
    static const int TITLE_FONT_SIZE = 26;
    static const int LABEL_FONT_SIZE = 18;
    static const int BUTTON_FONT_SIZE = 22;
    static const int NUMBER_FONT_SIZE = 16;

private:
    // 입력 조회 (Tab, 마우스)
    InputManager& m_inputManager;

    // 표시 대상 (Scene이 소유)
    Player* m_player;

    // 보스 (스폰 전에는 nullptr)
    const Boss* m_boss;

    // 보스 등장까지 남은 시간 (초)
    float m_bossTimer;

    // 텍스처
    int m_whiteTexture;         // 단색 사각형용 흰색 텍스처
    int m_hpBackTexture;        // 체력바 배경
    int m_hpFillTexture;        // 체력바 채우기
    int m_hpBorderTexture;      // 체력바 테두리
    int m_expBackTexture;       // 경험치바 배경
    int m_expBorderTexture;     // 경험치바 테두리

    // 폰트 (모든 UIManager가 공유, 한 번만 생성)
    int m_titleFont;            // 창 제목 (한글)
    int m_labelFont;            // 일반 글자 (한글)
    int m_buttonFont;           // 버튼 글자 (한글)
    int m_numberFont;           // HUD 숫자 (Squares)

    // 결과 창 텍스처
    int m_gameOverTexture;
    int m_gameClearTexture;

    // 스킬 아이콘 (64x64 x 4: 힐, 무적, 강화, 필살기)
    int m_skillIconTexture;

    // 스킬 준비 완료 깜빡임 (슬롯별)
    float m_readyFlashTimers[4];
    bool m_wasOnCooldown[4];

    // 결과 창
    bool m_isResultShown;
    bool m_isCleared;
    int m_resultKills;
    int m_resultScore;
    int m_hoverResultButton;            // -1: 없음, 0: 다시 하기, 1: 타이틀
    ResultAction m_resultAction;

    // 능력치 창 열림 여부
    bool m_isWindowOpen;

    // 마우스가 올라간 행 (-1: 없음)
    int m_hoverRow;

private:
    // =================================
    // HUD
    // =================================

    // 좌상단 HUD 그리기
    void RenderHUD() const;

    // 체력바 / 경험치바 (ratio: 0 ~ 1)
    void DrawHealthBar(float x, float y, float ratio) const;
    void DrawExpBar(float x, float y, float ratio) const;

    // 화면 상단: 보스 등장 타이머 / 보스 체력바 / 처치 메시지
    void RenderBossInfo() const;

    // 화면 하단: 스킬 쿨타임 바
    void RenderSkillBar() const;

    // 스킬 준비 완료 깜빡임 갱신
    void UpdateSkillFlash(float deltaTime);

    // =================================
    // 능력치 창
    // =================================

    // 능력치 창 그리기
    void RenderWindow() const;

    // 행 하나 출력
    void RenderRow(int row) const;

    // 행 영역 (화면 좌표)
    void GetRowRect(
        int row,
        float& x, float& y,
        float& width, float& height
    ) const;

    // 마우스 위치의 행 (-1: 없음)
    int GetRowAt(int mouseX, int mouseY) const;

    // 행이 강화 가능한지 / 강화 실행
    bool CanUpgradeRow(int row) const;
    void UpgradeRow(int row);

    // =================================
    // 결과 창
    // =================================

    // 결과 창 그리기
    void RenderResult() const;

    // 결과 창 버튼 영역 (index 0: 다시 하기, 1: 타이틀)
    void GetResultButtonRect(
        int index,
        float& x, float& y,
        float& width, float& height
    ) const;

public:
    explicit UIManager(InputManager& inputManager);

    // =================================
    // 그리기 도구 (다른 씬에서도 사용)
    // =================================

    // 단색 사각형 (color: ARGB)
    void DrawRect(
        float x, float y,
        float width, float height,
        DWORD color
    ) const;

    // 사각형 테두리 (두께 1)
    void DrawFrame(
        float x, float y,
        float width, float height,
        DWORD color
    ) const;

    // 텍스처 일부 출력
    void DrawImage(
        int texture,
        const RECT& source,
        float x, float y,
        float scaleX, float scaleY
    ) const;

    // 글자 출력
    void DrawString(
        int font,
        int x, int y,
        DWORD color,
        const char* text
    ) const;

    // 버튼 (배경 + 테두리 + 가운데 글자)
    void DrawButton(
        float x, float y,
        float width, float height,
        const char* label,
        bool hovered,
        bool enabled = true
    ) const;

    // 텍스처 전체를 가운데 정렬로 출력 (centerX, top 기준)
    void DrawImageCentered(
        int texture,
        float centerX, float top,
        float scale = 1.0f
    ) const;

    // 한글 / 영문 글자 폭 추정 (가운데 정렬용)
    static float EstimateTextWidth(const char* text, int fontSize);

    // 점이 사각형 안에 있는지
    static bool IsInside(
        int pointX, int pointY,
        float x, float y,
        float width, float height
    );

    // 폰트 번호
    int GetTitleFont() const;
    int GetLabelFont() const;
    int GetButtonFont() const;
    int GetNumberFont() const;


    // 리소스 로드
    bool Init(TextureManager& textureManager, Player* player);

    // 입력 처리 (Tab: 창 열기 / 닫기, 클릭: 강화) + 스킬 바 효과 갱신
    void Update(float deltaTime = 0.0f);

    void Render() const;

    // 능력치 창이 열려 있는지 (열려 있으면 게임 일시정지)
    bool IsWindowOpen() const;

    // 능력치 창 열기 / 닫기
    void SetWindowOpen(bool open);

    // 표시 대상 플레이어 변경 (씬 종료 시 nullptr)
    void SetPlayer(Player* player);

    // 보스 정보 (타이머 / 스폰된 보스)
    void SetBossTimer(float remainingSeconds);
    void SetBoss(const Boss* boss);

    // 결과 창 표시 (cleared: 보스 처치 여부)
    void ShowResult(bool cleared, int kills, int score);
    bool IsResultShown() const;

    // 결과 창에서 선택한 버튼 (한 번 읽으면 NONE으로 초기화)
    ResultAction ConsumeResultAction();
};
