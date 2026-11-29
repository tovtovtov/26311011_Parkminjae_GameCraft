#pragma once

#include "Scene.h"
#include "ResourceManager.h"
#include "InputManager.h"
#include "EntityManager.h"

#include "MapData.h"
#include "MapRenderer.h"
#include "CollisionManager.h"
#include "Camera.h"
#include "UIManager.h"

class Player;
class Boss;

// =================================
// 게임 플레이 씬
// - 메인 맵(Main_Stage) 로드, 충돌 정보 생성, 카메라
// - 플레이어 / 몬스터 / 나무 생성, 300초 후 보스 등장
// - 벽 윗면과 캐릭터 깊이 정렬 렌더링
// - UI (HUD, 스킬 바, 능력치 창, 결과 창)
// - 결과 창에서 다시 하기 / 타이틀로 씬 전환
// =================================

class SceneGamePlay : public Scene
{
private:
    // 공용 시스템 (App 소유)
    ResourceManager& m_resourceManager;
    InputManager& m_inputManager;

    // 맵 데이터 (Main_Stage 레이어)
    MapData m_groundMap;
    MapData m_wallMap;
    MapData m_wallRoofMap;
    MapData m_propsMap;
    MapData m_plantMap;
    MapData m_collisionLayerMap;

    // 벽 윗면 위에 놓인 Wall 타일 (윗면과 함께 캐릭터와 깊이 정렬)
    // m_wallMap에는 앞면 타일만 남김
    MapData m_wallTopMap;

    // 맵 렌더러
    MapRenderer m_groundRenderer;
    MapRenderer m_wallRenderer;
    MapRenderer m_wallRoofRenderer;
    MapRenderer m_propsRenderer;
    MapRenderer m_plantRenderer;
    MapRenderer m_wallTopRenderer;

    // 충돌 관리 (Entity보다 먼저 선언: Entity가 막힘 맵을 참조)
    CollisionManager m_collisionManager;

    // 카메라
    Camera m_camera;

    // UI (HUD, 능력치 창)
    UIManager m_uiManager;

    // 게임 객체 관리
    EntityManager m_entityManager;

    // 플레이어 (EntityManager 소유, 카메라 추적용)
    Player* m_player = nullptr;

    // 보스 (EntityManager 소유, 스폰 전 nullptr)
    // 사망 후에도 제거하지 않고 마지막 프레임으로 남김
    Boss* m_boss = nullptr;

    // 보스 등장까지 남은 시간 (초)
    float m_bossTimer = 300.0f;

    // 보스 등장 순간 화면 효과 남은 시간
    float m_bossFlashTimer = 0.0f;

    // 결과 창 대기 (사망 / 보스 처치 연출 후 표시)
    bool m_isResultPending = false;
    bool m_isCleared = false;
    float m_resultDelay = 0.0f;


private:
    // plant 레이어의 나무 타일을 Tree 오브젝트로 교체
    void CreateTreesFromPlantLayer();

    // Wall 레이어를 앞면(m_wallMap) / 윗면 위(m_wallTopMap)로 분리
    void SplitWallLayer();

    // 벽 윗면과 Entity를 깊이 순으로 섞어서 출력
    void RenderEntitiesWithWallTops();

    // 맵 중앙에 보스 생성
    void SpawnBoss();

    // 보스 전투 중 화면 전체에 검붉은 색 덧칠
    void RenderBossTint();

    // 플레이어 사망 / 보스 처치 확인 후 결과 창 표시
    void UpdateResult(float deltaTime);

public:
    SceneGamePlay(
        ResourceManager& resourceManager,
        InputManager& inputManager
    );

    ~SceneGamePlay() override;

    void Init() override;
    void Update() override;
    void Render() override;
    void Destroy() override;
};
