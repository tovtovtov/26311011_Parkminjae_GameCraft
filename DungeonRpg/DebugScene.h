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

class DebugScene : public Scene
{
private:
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

    // 배경 음악
    int m_backgroundMusic = -1;

private:
    // plant 레이어의 나무 타일을 Tree 오브젝트로 교체
    void CreateTreesFromPlantLayer();

    // Wall 레이어를 앞면(m_wallMap) / 윗면 위(m_wallTopMap)로 분리
    void SplitWallLayer();

    // 벽 윗면과 Entity를 깊이 순으로 섞어서 출력
    void RenderEntitiesWithWallTops();

public:
    DebugScene(
        ResourceManager& resourceManager,
        InputManager& inputManager
    );

    ~DebugScene() override;

    void Init() override;
    void Update() override;
    void Render() override;
    void Destroy() override;
};
