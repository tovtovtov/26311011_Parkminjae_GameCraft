#include "DebugScene.h"
#include "App.h"
#include "Player.h"
#include "Mob.h"

#include <iostream>

DebugScene::DebugScene(
    ResourceManager& resourceManager,
    InputManager& inputManager
)
    : m_resourceManager(resourceManager),
    m_inputManager(inputManager)
{
}

DebugScene::~DebugScene()
{
    Destroy();
}

void DebugScene::Init()
{
    auto& textureManager =
        m_resourceManager.GetTextureManager();

    auto& soundManager =
        m_resourceManager.GetSoundManager();

    auto& animationManager =
        m_resourceManager.GetAnimationManager();

    // =================================
    // 1. CSV 맵 데이터 로드
    // =================================

    bool groundLoaded = m_groundMap.LoadCSV(
        "resource/map/MapData/testmap_Ground.csv"
    );

    bool wallLoaded = m_wallMap.LoadCSV(
        "resource/map/MapData/testmap_Wall.csv"
    );

    bool wallRoofLoaded = m_wallRoofMap.LoadCSV(
        "resource/map/MapData/testmap_Roof.csv"
    );

    if (!groundLoaded || !wallLoaded || !wallRoofLoaded)
    {
        std::cerr << "Failed to load map data\n";
        return;
    }

    if (m_groundMap.GetWidth() != m_wallMap.GetWidth() ||
        m_groundMap.GetWidth() != m_wallRoofMap.GetWidth() ||
        m_groundMap.GetHeight() != m_wallMap.GetHeight() ||
        m_groundMap.GetHeight() != m_wallRoofMap.GetHeight())
    {
        std::cerr << "Map layer size mismatch\n";
        return;
    }

    // =================================
    // 2. 맵 텍스처 로드
    // =================================

    int groundTexture = textureManager.Load(
        "ground",
        "resource/map/Pixel_Art_Top_Down/Texture/TX Tileset Grass.png"
    );

    int wallTexture = textureManager.Load(
        "wall",
        "resource/map/Pixel_Art_Top_Down/Texture/TX Tileset Wall.png"
    );

    int wallRoofTexture = textureManager.Load(
        "wall_roof",
        "resource/map/Pixel_Art_Top_Down/Texture/TX Tileset Stone Ground.png"
    );

    if (groundTexture < 0 ||
        wallTexture < 0 ||
        wallRoofTexture < 0)
    {
        std::cerr << "Failed to load map textures\n";
        return;
    }

    // =================================
    // 3. 맵 렌더러 초기화
    // =================================

    m_groundRenderer.Init(
        &m_groundMap,
        groundTexture,
        256,
        256
    );

    m_wallRenderer.Init(
        &m_wallMap,
        wallTexture,
        512,
        512
    );

    m_wallRoofRenderer.Init(
        &m_wallRoofMap,
        wallRoofTexture,
        256,
        256
    );

    // =================================
    // 4. 플레이어 텍스처 로드
    // =================================

    int playerTexture = textureManager.Load(
        "player",
        "resource/character/player/skull_knight-Sheet.png"
    );

    if (playerTexture < 0)
    {
        std::cerr << "Failed to load player texture\n";
        return;
    }

    // =================================
    // 5-1. 플레이어 애니메이션 등록
    // =================================

    // Walk
    animationManager.AddFromRow(
        "walk_down", playerTexture, 0, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "walk_left", playerTexture, 1, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "walk_right", playerTexture, 2, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "walk_up", playerTexture, 3, 6, 0.07f, 64, 64
    );

    // Idle
    animationManager.AddFromRow(
        "idle_down", playerTexture, 4, 6, 0.15f, 64, 64
    );

    animationManager.AddFromRow(
        "idle_left", playerTexture, 5, 6, 0.15f, 64, 64
    );

    animationManager.AddFromRow(
        "idle_right", playerTexture, 6, 6, 0.15f, 64, 64
    );

    animationManager.AddFromRow(
        "idle_up", playerTexture, 7, 6, 0.15f, 64, 64
    );

    // Attack
    animationManager.AddFromRow(
        "attack_down", playerTexture, 8, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "attack_up", playerTexture, 9, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "attack_left", playerTexture, 10, 6, 0.07f, 64, 64
    );

    animationManager.AddFromRow(
        "attack_right", playerTexture, 11, 6, 0.07f, 64, 64
    );

    // =================================
    // 5-2. 몹 애니메이션 등록
    // =================================

    auto RegisterMobAnimation =
        [&](const std::string& prefix,
            const std::string& action,
            const std::string& direction,
            const std::string& path,
            int frameCount = 6,
            float duration = 0.12f)
        {
            std::string name =
                prefix + "_" + action + "_" + direction;

            int texture = textureManager.Load(name, path);

            if (texture < 0)
            {
                std::cerr << "Failed to load: "
                    << path << '\n';

                return false;
            }

            return animationManager.AddFromRow(
                name,
                texture,
                0,
                frameCount,
                duration,
                48,
                48
            );
        };

    std::string mob1Path =
        "resource/character/monster/1/";

    std::string mob1Directions[] =
    {
        "down", "left", "right", "up"
    };

    std::string mob1Files[] =
    {
        "D", "S", "S", "U"
    };

    for (int i = 0; i < 4; ++i)
    {
        std::string direction = mob1Directions[i];
        std::string file = mob1Files[i];

        // Walk
        std::string walkPath =
            mob1Path + file + "_Walk.png";

        RegisterMobAnimation(
            "monster1", "walk", direction,
            walkPath
        );

        // Idle: Walk의 첫 프레임 사용
        RegisterMobAnimation(
            "monster1", "idle", direction,
            walkPath, 1, 0.15f
        );

        // Death
        RegisterMobAnimation(
            "monster1", "death", direction,
            mob1Path + file + "_Death.png"
        );

        // Attack: Special 리소스 사용
        RegisterMobAnimation(
            "monster1", "attack", direction,
            mob1Path + file + "_Special.png"
        );
    }

    std::string mob2Path =
        "resource/character/monster/2/";

    std::string mob2Directions[] =
    {
        "down", "left", "right", "up"
    };

    std::string mob2Files[] =
    {
        "D", "L", "R", "U"
    };

    for (int i = 0; i < 4; ++i)
    {
        std::string direction = mob2Directions[i];
        std::string file = mob2Files[i];

        std::string walkPath =
            mob2Path + file + "_Walk.png";

        // Walk
        RegisterMobAnimation(
            "monster2", "walk", direction,
            walkPath
        );

        // Idle: Walk의 첫 프레임 사용
        RegisterMobAnimation(
            "monster2", "idle", direction,
            walkPath, 1, 0.15f
        );

        // Death
        RegisterMobAnimation(
            "monster2", "death", direction,
            mob2Path + file + "_Death.png"
        );

        // Attack
        RegisterMobAnimation(
            "monster2", "attack", direction,
            mob2Path + file + "_Attack.png"
        );
    }

    // =================================
    // 플레이어 생성
    // =================================

    Player* player = m_entityManager.CreateEntity<Player>(
        m_inputManager,
        animationManager,
        m_entityManager
    );

    // =================================
    // 몬스터 생성
    // =================================

    // 몬스터 1
    m_entityManager.CreateEntity<Mob>(
        VEC2{ 800.0f, 480.0f },
        * player,
        m_groundMap,
        m_wallMap,
        animationManager,
        30,
        70.0f,
        6.0f,
        9.0f,
        5,
        10,
        "monster1"
    );

    // 몬스터 2
    m_entityManager.CreateEntity<Mob>(
        VEC2{ 1120.0f, 800.0f },
        * player,
        m_groundMap,
        m_wallMap,
        animationManager,
        50,
        55.0f,
        6.0f,
        9.0f,
        5,
        10,
        "monster2"
    );

    // =================================
    // 7. 배경 음악
    // =================================

    /*m_backgroundMusic = soundManager.Load(
        "background_music",
        "resource/sound/the_mountain_retro_game.mp3"
    );

    soundManager.Play("background_music", true);*/
}

void DebugScene::Update()
{
    float deltaTime =
        App::GetInstance().GetTimeSystem().GetDeltaTime();

    // 모든 활성 Entity 업데이트
    m_entityManager.Update(deltaTime);
}

void DebugScene::Render()
{
    // 바닥
    m_groundRenderer.Render();

    // 플레이어 및 게임 객체
    m_entityManager.Render();

    // 지붕 및 벽
    m_wallRoofRenderer.Render();
    m_wallRenderer.Render();
}

void DebugScene::Destroy()
{
    // 생성된 모든 Entity 삭제
    m_entityManager.Clear();
}
