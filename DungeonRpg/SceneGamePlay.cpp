#include "SceneGamePlay.h"
#include "App.h"
#include "Player.h"
#include "Mob.h"
#include "Tree.h"
#include "Boss.h"
#include "SceneTitle.h"

#include <iostream>
#include <vector>

namespace
{
    // 벽 높이 (타일): 윗면 아래 앞면 줄 수
    // 윗면 타일의 실제 바닥 위치 = 윗면 + WALL_HEIGHT 줄
    const int WALL_HEIGHT = 2;

    // 보스 등장 시간 (초)
    const float BOSS_SPAWN_TIME = 300.0f;

    // 결과 창 표시 전 대기 (사망 / 처치 연출)
    const float GAME_OVER_DELAY = 1.2f;
    const float GAME_CLEAR_DELAY = 2.5f;

    // 처치 1회당 점수
    const int SCORE_PER_KILL = 200;

    // 테스트 키 사용 여부 (F1: 보스 즉시 등장, F2: 최대 레벨)
    // 제출 / 배포 시 false로 바꾸면 비활성화
    const bool ENABLE_CHEAT_KEYS = true;

    // 보스 등장 화면 효과 (검붉은 색)
    const float BOSS_FLASH_DURATION = 1.5f;     // 등장 순간 강한 효과가 옅어지는 시간
    const int BOSS_TINT_ALPHA = 0x40;           // 보스전 동안 유지되는 투명도
    const int BOSS_FLASH_ALPHA = 0xA0;          // 등장 순간 투명도
    const DWORD BOSS_TINT_RGB = 0x00500008;     // 검붉은 색 (RGB)

    // 맵 중앙 타일 (플레이어 시작 / 보스 등장 위치)
    const int CENTER_TILE_X = 45;
    const int CENTER_TILE_Y = 45;
}

SceneGamePlay::SceneGamePlay(
    ResourceManager& resourceManager,
    InputManager& inputManager
)
    : m_resourceManager(resourceManager),
    m_inputManager(inputManager),
    m_uiManager(inputManager)
{
}

SceneGamePlay::~SceneGamePlay()
{
    Destroy();
}

void SceneGamePlay::Init()
{
    auto& textureManager =
        m_resourceManager.GetTextureManager();

    auto& soundManager =
        m_resourceManager.GetSoundManager();

    auto& animationManager =
        m_resourceManager.GetAnimationManager();

    // =================================
    // 1. CSV 맵 데이터 로드 (Main_Stage)
    // =================================

    const std::string mapPath = "resource/map/MapData/Main_Stage_";

    bool loaded =
        m_groundMap.LoadCSV(mapPath + "ground.csv") &&
        m_wallMap.LoadCSV(mapPath + "Wall.csv") &&
        m_wallRoofMap.LoadCSV(mapPath + "roof.csv") &&
        m_propsMap.LoadCSV(mapPath + "props.csv") &&
        m_plantMap.LoadCSV(mapPath + "plant.csv") &&
        m_collisionLayerMap.LoadCSV(mapPath + "collision.csv");

    if (!loaded)
    {
        std::cerr << "Failed to load map data\n";
        return;
    }

    const MapData* layers[] =
    {
        &m_wallMap, &m_wallRoofMap, &m_propsMap,
        &m_plantMap, &m_collisionLayerMap
    };

    for (const MapData* layer : layers)
    {
        if (layer->GetWidth() != m_groundMap.GetWidth() ||
            layer->GetHeight() != m_groundMap.GetHeight())
        {
            std::cerr << "Map layer size mismatch\n";
            return;
        }
    }

    // =================================
    // 2. 맵 텍스처 로드
    // =================================

    const std::string texturePath =
        "resource/map/Pixel_Art_Top_Down/Texture/";

    int groundTexture = textureManager.Load(
        "ground", texturePath + "TX Tileset Grass.png"
    );

    int wallTexture = textureManager.Load(
        "wall", texturePath + "TX Tileset Wall.png"
    );

    int wallRoofTexture = textureManager.Load(
        "wall_roof", texturePath + "TX Tileset Stone Ground.png"
    );

    int propsTexture = textureManager.Load(
        "props", texturePath + "TX Props with Shadow.png"
    );

    int plantTexture = textureManager.Load(
        "plant", texturePath + "TX Plant with Shadow.png"
    );

    if (groundTexture < 0 ||
        wallTexture < 0 ||
        wallRoofTexture < 0 ||
        propsTexture < 0 ||
        plantTexture < 0)
    {
        std::cerr << "Failed to load map textures\n";
        return;
    }

    // =================================
    // 3. 맵 렌더러 초기화
    // =================================

    m_groundRenderer.Init(&m_groundMap, groundTexture, 256, 256);
    m_wallRenderer.Init(&m_wallMap, wallTexture, 512, 512);
    m_wallRoofRenderer.Init(&m_wallRoofMap, wallRoofTexture, 256, 256);
    m_propsRenderer.Init(&m_propsMap, propsTexture, 512, 512);
    m_plantRenderer.Init(&m_plantMap, plantTexture, 512, 512);

    // 벽 윗면 위 장식 타일 분리 (같은 Wall 텍스처 사용)
    SplitWallLayer();
    m_wallTopRenderer.Init(&m_wallTopMap, wallTexture, 512, 512);

    // =================================
    // 3-1. 충돌 정보 생성
    // =================================

    // 큰 장애물 소품 타일 (석상, 상자, 비석, 통, 표지판, 큰 바위 등)
    // 석상 머리, 룬 문양, 작은 돌, 투명 타일은 통과
    const std::vector<int> blockingPropTiles =
    {
        30, 35, 46, 51, 55, 71, 78, 83, 85, 91,
        107, 109, 115, 123, 125, 137, 149, 151, 167,
        242, 243, 244, 249
    };

    m_collisionManager.Build(
        m_groundMap,
        m_collisionLayerMap,
        m_wallRoofMap,
        m_propsMap,
        blockingPropTiles,
        WALL_HEIGHT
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

    // Hurt (피격 경직, 5프레임)
    animationManager.AddFromRow(
        "hurt_right", playerTexture, 12, 5, 0.06f, 64, 64
    );

    animationManager.AddFromRow(
        "hurt_left", playerTexture, 13, 5, 0.06f, 64, 64
    );

    animationManager.AddFromRow(
        "hurt_down", playerTexture, 14, 5, 0.06f, 64, 64
    );

    animationManager.AddFromRow(
        "hurt_up", playerTexture, 15, 5, 0.06f, 64, 64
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
    // 5-3. 스킬 이펙트 애니메이션 등록
    // =================================

    auto RegisterEffect =
        [&](const std::string& name,
            const std::string& path,
            int frameCount,
            float duration,
            int width,
            int height)
        {
            int texture = textureManager.Load(name, path);

            if (texture < 0)
            {
                std::cerr << "Failed to load: "
                    << path << '\n';

                return false;
            }

            return animationManager.AddFromStrip(
                name,
                texture,
                frameCount,
                duration,
                width,
                height
            );
        };

    std::string effectPath =
        "resource/effect/PixelHolyEffectsPack/Skills/";

    // 힐 (64x64, 12프레임)
    RegisterEffect(
        "fx_heal", effectPath + "Heal.png",
        12, 0.06f, 64, 64
    );

    // 무적 보호막 (64x64, 11프레임, 반복 재생)
    RegisterEffect(
        "fx_shield", effectPath + "HolyShield.png",
        11, 0.08f, 64, 64
    );

    // 강화 버프 발동 (64x128, 13프레임)
    RegisterEffect(
        "fx_enhance", effectPath + "SwordOfJustice.png",
        13, 0.1f, 64, 128
    );

    // 필살기 빛 기둥 (128x128, 12프레임)
    RegisterEffect(
        "fx_pillar", effectPath + "HeavensFury.png",
        12, 0.07f, 128, 128
    );

    // 검기 3종 x 4방향 (64x64)
    // 오른쪽은 원본, 나머지 방향은 회전 / 반전한 시트 사용
    // 비행 시간(약 0.6초) 동안 한 번 재생되도록 프레임 시간 설정
    {
        const char* slashTypes[] = { "A", "B", "C" };
        const char* slashKeys[] = { "a", "b", "c" };
        const int slashFrames[] = { 5, 4, 7 };

        const char* directions[] = { "right", "left", "up", "down" };
        const char* fileSuffix[] = { "", "_Left", "_Up", "_Down" };

        for (int type = 0; type < 3; ++type)
        {
            float frameDuration =
                0.6f / static_cast<float>(slashFrames[type]);

            for (int dir = 0; dir < 4; ++dir)
            {
                std::string name =
                    std::string("fx_slash_") +
                    slashKeys[type] + "_" + directions[dir];

                std::string path =
                    effectPath + "HolySlash_" +
                    slashTypes[type] + fileSuffix[dir] + ".png";

                RegisterEffect(
                    name, path,
                    slashFrames[type], frameDuration, 64, 64
                );
            }
        }
    }

    // =================================
    // 5-4. 나무 애니메이션 등록 (208x208, 9프레임)
    // =================================

    for (int type = 1; type <= Tree::TYPE_COUNT; ++type)
    {
        std::string prefix = "tree" + std::to_string(type);
        std::string path =
            "resource/object/tree/Tree" + std::to_string(type);

        int rightTexture = textureManager.Load(
            prefix + "_fall_right", path + "_FallRight.png"
        );

        int leftTexture = textureManager.Load(
            prefix + "_fall_left", path + "_FallLeft.png"
        );

        if (rightTexture < 0 || leftTexture < 0)
        {
            std::cerr << "Failed to load tree texture: "
                << path << '\n';

            continue;
        }

        // 서 있는 모습: 쓰러짐 시트 첫 프레임
        animationManager.AddFromStrip(
            prefix + "_idle", rightTexture, 1, 1.0f, 208, 208
        );

        animationManager.AddFromStrip(
            prefix + "_fall_right", rightTexture, 9, 0.08f, 208, 208
        );

        animationManager.AddFromStrip(
            prefix + "_fall_left", leftTexture, 9, 0.08f, 208, 208
        );
    }

    // =================================
    // 5-5. 보스 애니메이션 등록 (128x64, 행 = 동작)
    // 오른쪽 시트 = 원본, 왼쪽 시트 = 프레임별 좌우 반전
    // =================================

    {
        const std::string bossPath =
            "resource/character/boss/Demon_sword/";

        int rightTexture = textureManager.Load(
            "boss_right", bossPath + "Boss_Right.png"
        );

        int leftTexture = textureManager.Load(
            "boss_left", bossPath + "Boss_Left.png"
        );

        struct BossClip
        {
            const char* action;
            int row;
            int frames;
            float duration;
        };

        // idle, walk, run1, run2, attack combo, dash attack, hit, death
        // 이동은 run1만 사용
        const BossClip clips[] =
        {
            { "idle",  0, 7,  0.12f },
            { "run",   2, 8,  0.08f },
            { "combo", 4, 14, 0.07f },
            { "dash",  5, 7,  0.08f },
            { "hit",   6, 2,  0.15f },
            { "death", 7, 9,  0.12f }
        };

        if (rightTexture < 0 || leftTexture < 0)
        {
            std::cerr << "Failed to load boss texture\n";
        }
        else
        {
            for (const BossClip& clip : clips)
            {
                std::string name = std::string("boss_") + clip.action;

                animationManager.AddFromStrip(
                    name + "_right", rightTexture,
                    clip.frames, clip.duration, 128, 64, clip.row
                );

                animationManager.AddFromStrip(
                    name + "_left", leftTexture,
                    clip.frames, clip.duration, 128, 64, clip.row
                );
            }
        }
    }

    // =================================
    // 6. 플레이어 생성 (중앙 광장)
    // =================================

    const int tileSize = m_groundMap.GetTileSize();

    m_player = m_entityManager.CreateEntity<Player>(
        m_inputManager,
        animationManager,
        m_entityManager
    );

    // 발 위치가 중앙 타일(45, 45) 가운데에 오도록 배치
    // (Player 발 위치 = 좌상단 + (64, 94))
    m_player->SetPosition(VEC2{
        CENTER_TILE_X * tileSize + tileSize * 0.5f - 64.0f,
        CENTER_TILE_Y * tileSize + tileSize * 0.5f - 94.0f
    });

    m_player->SetCollisionManager(&m_collisionManager);

    // =================================
    // 6-1. 나무 오브젝트 생성
    // =================================

    CreateTreesFromPlantLayer();

    // =================================
    // 6-2. 몬스터 생성
    // 타일 좌표는 중앙에서 도달 가능하고 주변 3x3이 비어 있는 위치
    // 안쪽: monster1, 바깥쪽: monster2 (더 강함)
    // =================================

    // 타일 좌표 -> Mob 좌상단 (Mob 발 위치 = 좌상단 + (48, 72))
    auto MobPosition = [tileSize](int tileX, int tileY)
        {
            return VEC2{
                tileX * tileSize + tileSize * 0.5f - 48.0f,
                tileY * tileSize + tileSize * 0.5f - 72.0f
            };
        };

    const MapData& blockMap = m_collisionManager.GetBlockMap();

    // 안쪽 구역: monster1
    const int innerSpawns[][2] =
    {
        { 60, 41 }, { 35, 46 }, { 41, 35 }, { 64, 48 }, { 55, 37 },
        { 57, 61 }, { 39, 53 }, { 55, 51 }, { 28, 32 }, { 61, 54 },
        { 27, 48 }, { 31, 41 }, { 38, 28 }, { 53, 28 }
    };

    for (const auto& spawn : innerSpawns)
    {
        m_entityManager.CreateEntity<Mob>(
            MobPosition(spawn[0], spawn[1]),
            *m_player,
            m_groundMap,
            blockMap,
            animationManager,
            45,         // 체력
            75.0f,      // 이동 속도
            6.0f,       // 감지 거리 (타일)
            9.0f,       // 추적 포기 거리 (타일)
            3,          // 최소 배회 반경
            6,          // 최대 배회 반경
            "monster1",
            8,          // 공격력
            44.0f,      // 공격 거리 (px)
            1.4f,       // 공격 쿨타임
            6           // 처치 경험치
        );
    }

    // 바깥 구역: monster2 (더 강함)
    const int outerSpawns[][2] =
    {
        { 84, 38 }, { 49, 6 }, { 5, 60 }, { 14, 71 }, { 6, 72 }, { 25, 9 },
        { 58, 17 }, { 31, 81 }, { 38, 68 }, { 61, 67 }, { 75, 41 }, { 41, 21 },
        { 12, 61 }, { 53, 68 }, { 68, 54 }, { 38, 82 }, { 82, 28 }, { 84, 52 },
        { 68, 68 }, { 71, 7 }, { 45, 83 }, { 8, 41 }, { 60, 83 }, { 71, 21 }
    };

    for (const auto& spawn : outerSpawns)
    {
        m_entityManager.CreateEntity<Mob>(
            MobPosition(spawn[0], spawn[1]),
            *m_player,
            m_groundMap,
            blockMap,
            animationManager,
            100,        // 체력
            65.0f,      // 이동 속도
            7.0f,       // 감지 거리 (타일)
            11.0f,      // 추적 포기 거리 (타일)
            3,          // 최소 배회 반경
            6,          // 최대 배회 반경
            "monster2",
            14,         // 공격력
            52.0f,      // 공격 거리 (px)
            1.8f,       // 공격 쿨타임
            14          // 처치 경험치
        );
    }

    // =================================
    // 6-3. 카메라
    // =================================

    m_camera.SetViewSize(1280.0f, 720.0f);

    m_camera.SetWorldSize(
        m_collisionManager.GetWorldWidth(),
        m_collisionManager.GetWorldHeight()
    );

    m_camera.Follow(m_player->GetCenter());

    Camera::SetCurrent(&m_camera);

    // =================================
    // 6-4. UI
    // =================================

    m_uiManager.Init(textureManager, m_player);

    // 결과 창 대기 초기화
    m_isResultPending = false;
    m_isCleared = false;
    m_resultDelay = 0.0f;

    // 보스 타이머
    m_boss = nullptr;
    m_bossTimer = BOSS_SPAWN_TIME;
    m_bossFlashTimer = 0.0f;
    m_uiManager.SetBossTimer(m_bossTimer);
    m_uiManager.SetBoss(nullptr);

    // =================================
    // 7. 배경 음악 (타이틀에서 이어지면 다시 시작하지 않음)
    // =================================

    if (!soundManager.IsPlaying("bgm"))
        soundManager.Play("bgm", true);
}

void SceneGamePlay::CreateTreesFromPlantLayer()
{
    auto& animationManager =
        m_resourceManager.GetAnimationManager();

    for (int y = 0; y < m_plantMap.GetHeight(); ++y)
    {
        for (int x = 0; x < m_plantMap.GetWidth(); ++x)
        {
            for (int type = 0; type < Tree::TYPE_COUNT; ++type)
            {
                const Tree::TreeInfo& info = Tree::GetInfo(type);

                // 좌상단 타일과 밑동 타일이 모두 일치하면 나무 블록
                if (m_plantMap.GetTile(x, y) != info.topLeftTile)
                    continue;

                if (m_plantMap.GetTile(
                    x + info.trunkTileX,
                    y + info.trunkTileY) != info.trunkTile)
                    continue;

                // plant 레이어에서 나무 타일 제거 (Tree가 대신 그림)
                for (int dy = 0; dy < info.heightTiles; ++dy)
                {
                    for (int dx = 0; dx < info.widthTiles; ++dx)
                    {
                        int expected =
                            info.topLeftTile + dy * 16 + dx;

                        if (m_plantMap.GetTile(x + dx, y + dy) == expected)
                            m_plantMap.SetTile(x + dx, y + dy, -1);
                    }
                }

                m_entityManager.CreateEntity<Tree>(
                    animationManager,
                    m_collisionManager,
                    *m_player,
                    type,
                    x,
                    y
                );

                break;
            }
        }
    }
}

void SceneGamePlay::SplitWallLayer()
{
    m_wallTopMap.Create(
        m_wallMap.GetWidth(),
        m_wallMap.GetHeight(),
        -1
    );

    for (int y = 0; y < m_wallMap.GetHeight(); ++y)
    {
        for (int x = 0; x < m_wallMap.GetWidth(); ++x)
        {
            int tile = m_wallMap.GetTile(x, y);

            // 윗면 위에 놓인 Wall 타일은 윗면 쪽으로 이동
            if (tile != -1 && m_wallRoofMap.GetTile(x, y) != -1)
            {
                m_wallTopMap.SetTile(x, y, tile);
                m_wallMap.SetTile(x, y, -1);
            }
        }
    }
}

void SceneGamePlay::SpawnBoss()
{
    if (m_boss != nullptr || m_player == nullptr)
        return;

    const int tileSize = m_groundMap.GetTileSize();

    VEC2 centerFoot{
        CENTER_TILE_X * tileSize + tileSize * 0.5f,
        CENTER_TILE_Y * tileSize + tileSize * 0.5f
    };

    m_boss = m_entityManager.CreateEntity<Boss>(
        centerFoot,
        *m_player,
        m_groundMap,
        m_collisionManager.GetBlockMap(),
        m_collisionManager,
        m_resourceManager.GetAnimationManager()
    );

    m_uiManager.SetBoss(m_boss);

    // 등장 순간 화면 효과 시작
    m_bossFlashTimer = BOSS_FLASH_DURATION;
}

void SceneGamePlay::RenderBossTint()
{
    // 보스 전투 중에만 (등장 전 / 처치 후에는 없음)
    if (m_boss == nullptr || m_boss->IsDead())
        return;

    // 등장 순간에는 진하게, 이후 일정한 투명도로 유지
    float flashRatio = (m_bossFlashTimer > 0.0f)
        ? m_bossFlashTimer / BOSS_FLASH_DURATION
        : 0.0f;

    int alpha = static_cast<int>(
        BOSS_TINT_ALPHA + (BOSS_FLASH_ALPHA - BOSS_TINT_ALPHA) * flashRatio
        );

    DWORD color = (static_cast<DWORD>(alpha) << 24) | BOSS_TINT_RGB;

    m_uiManager.DrawRect(0.0f, 0.0f, 1280.0f, 720.0f, color);
}

void SceneGamePlay::UpdateResult(float deltaTime)
{
    if (m_player == nullptr || m_uiManager.IsResultShown())
        return;

    if (!m_isResultPending)
    {
        // 플레이어 사망 -> GAME OVER
        if (m_player->IsDead())
        {
            m_isResultPending = true;
            m_isCleared = false;
            m_resultDelay = GAME_OVER_DELAY;
        }
        // 보스 처치 -> GAME CLEAR
        else if (m_boss != nullptr && m_boss->IsDead())
        {
            m_isResultPending = true;
            m_isCleared = true;
            m_resultDelay = GAME_CLEAR_DELAY;
        }

        return;
    }

    m_resultDelay -= deltaTime;

    if (m_resultDelay <= 0.0f)
    {
        int kills = m_player->GetKillCount();

        m_uiManager.ShowResult(m_isCleared, kills, kills * SCORE_PER_KILL);

        // 배경 음악을 멈추고 결과에 따라 승리 / 패배 사운드
        SoundManager& sound = m_resourceManager.GetSoundManager();

        sound.Stop("bgm");
        sound.Play(m_isCleared ? "complete" : "defeated");
    }
}

void SceneGamePlay::Update()
{
    float deltaTime =
        App::GetInstance().GetTimeSystem().GetDeltaTime();

    // UI 입력 (Tab: 능력치 창, 결과 창 버튼) + 스킬 바 효과
    m_uiManager.Update(deltaTime);

    // 결과 창 버튼 처리 (씬 교체는 다음 프레임에 적용)
    switch (m_uiManager.ConsumeResultAction())
    {
    case UIManager::ResultAction::RETRY:
        App::GetInstance().GetSceneManager().RequestChangeScene(
            new SceneGamePlay(m_resourceManager, m_inputManager)
        );
        return;

    case UIManager::ResultAction::TITLE:
        App::GetInstance().GetSceneManager().RequestChangeScene(
            new SceneTitle(m_resourceManager, m_inputManager)
        );
        return;

    default:
        break;
    }

    // 능력치 창 / 결과 창이 떠 있으면 게임 일시정지
    if (m_uiManager.IsWindowOpen() || m_uiManager.IsResultShown())
        return;

    // 보스 등장 타이머
    if (m_boss == nullptr)
    {
        m_bossTimer -= deltaTime;

        // 테스트 키 F1: 보스 즉시 등장
        if (ENABLE_CHEAT_KEYS && m_inputManager.IsDown(VK_F1))
            m_bossTimer = 0.0f;

        if (m_bossTimer <= 0.0f)
        {
            m_bossTimer = 0.0f;
            SpawnBoss();
        }

        m_uiManager.SetBossTimer(m_bossTimer);
    }

    // 테스트 키 F2: 모든 능력치 / 스킬 최대 레벨
    if (ENABLE_CHEAT_KEYS && m_player != nullptr &&
        m_inputManager.IsDown(VK_F2))
    {
        m_player->CheatMaxLevel();
    }

    // 보스 등장 효과 시간 감소
    if (m_bossFlashTimer > 0.0f)
        m_bossFlashTimer -= deltaTime;

    // 모든 활성 Entity 업데이트
    m_entityManager.Update(deltaTime);

    // 캐릭터끼리 겹침 해소
    m_collisionManager.ResolveCharacterOverlaps(m_entityManager);

    // 사망 / 종료된 Entity 제거
    m_entityManager.RemoveInactive();

    // 카메라가 플레이어를 따라감
    if (m_player != nullptr)
    {
        m_camera.Follow(m_player->GetCenter());
    }

    // 사망 / 보스 처치 확인
    UpdateResult(deltaTime);
}

void SceneGamePlay::RenderEntitiesWithWallTops()
{
    const int tileSize = m_groundMap.GetTileSize();

    std::vector<Entity*> renderList = m_entityManager.GetRenderList();

    // 화면에 보이는 줄 범위
    const VEC2& cameraPosition = m_camera.GetPosition();

    int startRow = static_cast<int>(cameraPosition.y) / tileSize - 1;
    int endRow = static_cast<int>(
        cameraPosition.y + m_camera.GetViewHeight()
        ) / tileSize + 1;

    if (startRow < 0)
        startRow = 0;

    if (endRow > m_groundMap.GetHeight() - 1)
        endRow = m_groundMap.GetHeight() - 1;

    size_t index = 0;

    for (int row = startRow; row <= endRow; ++row)
    {
        // 이 줄 윗면의 깊이 = 벽 앞면 바닥선
        float rowDepth =
            static_cast<float>((row + WALL_HEIGHT + 1) * tileSize);

        // 벽 바닥선보다 위(뒤)에 있는 Entity를 먼저 그림
        while (index < renderList.size() &&
            renderList[index]->GetRenderDepth() < rowDepth)
        {
            renderList[index]->Render();
            ++index;
        }

        // 윗면 -> 윗면 위 장식 순서
        m_wallRoofRenderer.RenderRow(row);
        m_wallTopRenderer.RenderRow(row);
    }

    // 남은 Entity (화면 아래쪽, 이펙트)
    while (index < renderList.size())
    {
        renderList[index]->Render();
        ++index;
    }
}

void SceneGamePlay::Render()
{
    // 바닥 및 캐릭터보다 아래 레이어 (벽 앞면 포함)
    m_groundRenderer.Render();
    m_wallRenderer.Render();
    m_propsRenderer.Render();
    m_plantRenderer.Render();

    // 캐릭터 / 오브젝트와 벽 윗면 (깊이 정렬)
    RenderEntitiesWithWallTops();

    // 보스 전투 화면 효과 (UI 아래)
    RenderBossTint();

    // UI는 항상 맨 위
    m_uiManager.Render();
}

void SceneGamePlay::Destroy()
{
    // 생성된 모든 Entity 삭제
    m_entityManager.Clear();

    m_player = nullptr;
    m_boss = nullptr;

    // UI가 플레이어 / 보스를 참조하지 않도록 해제
    m_uiManager.SetPlayer(nullptr);
    m_uiManager.SetBoss(nullptr);

    // 이 씬의 카메라 등록 해제
    if (Camera::GetCurrent() == &m_camera)
    {
        Camera::SetCurrent(nullptr);
    }
}
