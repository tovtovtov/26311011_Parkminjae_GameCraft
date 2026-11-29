#pragma once

// =================================
// 키보드 / 마우스 입력 조회 (엔진 입력 상태를 감싼 클래스)
// =================================

class InputManager
{
private:
    // 엔진이 관리하는 키보드 상태 배열 (256개 키)
    const unsigned char* m_keyboard;

public:
    InputManager();

    // 키보드 상태 갱신 (매 프레임 한 번)
    void Update();

    // 키를 누른 순간인지 확인
    bool IsDown(int key) const;

    // 키를 누르고 있는지 확인
    bool IsPress(int key) const;

    // 키를 뗀 순간인지 확인
    bool IsUp(int key) const;

    // =================================
    // 마우스 (button: 0 왼쪽, 1 오른쪽, 2 가운데)
    // =================================

    // 마우스 화면 좌표
    int GetMouseX() const;
    int GetMouseY() const;

    // 버튼을 누른 순간인지 확인
    bool IsMouseDown(int button) const;

    // 버튼을 누르고 있는지 확인
    bool IsMousePress(int button) const;
};
