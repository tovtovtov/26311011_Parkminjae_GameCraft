#pragma once

// =================================
// 씬 인터페이스 (순수 가상 함수만 가진 추상 클래스)
// 타이틀 / 게임플레이 씬이 상속해서 구현
// =================================

class Scene
{
public:
    virtual ~Scene() = default;

    // 씬 초기화 (리소스 로드, 객체 생성)
    virtual void Init() = 0;

    // 씬 업데이트 (매 프레임)
    virtual void Update() = 0;

    // 씬 렌더링 (매 프레임)
    virtual void Render() = 0;

    // 씬 종료 (객체 정리)
    virtual void Destroy() = 0;
};
