#pragma once
#include "game_config.h"
#include "audio.h"
#include "lightfeather_math.h"
#include "lightfeather_data.h"
#include "lightfeather_ui.h"
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

struct Guard {
    lightfeather::Vec2 pos{};
    lightfeather::Vec2 facing{ 1.0f, 0.0f };
    lightfeather::Vec2 lastKnownPos{};
    std::vector<lightfeather::Vec2> patrol; // tile-center waypoints
    int waypoint = 0;
    GuardState state = GuardState::Patrol;
    float suspicion = 0.0f;      // 0..1
    float loseSight = 0.0f;
    float alertFlash = 0.0f;
};

struct LootItem {
    lightfeather::Vec2 pos{};
    int value = 25;
    bool big = false;
    bool taken = false;
};

struct Medkit {
    lightfeather::Vec2 pos{};
    bool taken = false;
};

struct FloatText {
    lightfeather::Vec2 pos{};
    std::string text;
    float life = 0.0f;
    float maxLife = 1.0f;
    lightfeather::Color color{ 1,1,1,1 };
};

namespace game {
void SetupBindings(lightfeather::Input& input);
const char* BindingLabel(const lightfeather::Input::Binding& binding);
} // namespace game

class StealthGame : public lightfeather::IGame {
public:
    void Initialize(lightfeather::Engine& engine) override;
    void OnResize(int width, int height) override;
    void Update(float dt, lightfeather::Input& input) override;
    void Render(lightfeather::Renderer& renderer) override;
    bool WantsQuit() const override { return m_wantsQuit; }

private:
    // config (game_config.cpp)
    void LoadConfig();
    void SaveConfig();
    void RequestConfigSave();
    void ApplyConfigValues();
    void ApplyInputSettings(lightfeather::Input& input);
    void ApplyAudioSettings();
    void ResetSettings(lightfeather::Input& input);
    void SyncInputContext(lightfeather::Input& input);
    void StopVibration(lightfeather::Input& input);
    void PulseVibration(lightfeather::Input& input, float left, float right, float seconds);
    void EnsureUi(lightfeather::Renderer& renderer);

    // simulation (game_simulation.cpp)
    void NewRun();
    void BuildFloor(int floor);
    void GenerateMap();
    void PlaceEntities();
    void UpdatePlaying(float dt, lightfeather::Input& input);
    void UpdatePlayer(float dt, lightfeather::Input& input);
    void UpdateGuards(float dt);
    void UpdateVisibility();
    void CheckPickups(lightfeather::Input& input);
    void TryDescend();
    void DamagePlayer(int amount);
    void SpawnFloatText(const lightfeather::Vec2& pos, const std::string& text, const lightfeather::Color& color);
    bool CanWalk(float x, float y, float radius) const;
    bool IsSolid(int tx, int ty) const;
    bool HasLineOfSight(const lightfeather::Vec2& a, const lightfeather::Vec2& b) const;
    int TileIndex(int x, int y) const { return y * game::Rules::kMapW + x; }
    Tile GetTile(int x, int y) const;
    void SetTile(int x, int y, Tile t);
    lightfeather::Vec2 TileCenter(int x, int y) const;
    lightfeather::Vec2 RandomFloorPos();
    float TileVisibility(int tx, int ty) const;

    // render (game_render.cpp)
    void RenderWorld(lightfeather::Renderer& renderer);
    void RenderMap(lightfeather::Renderer& renderer, float ox, float oy, float ts);
    void RenderEntities(lightfeather::Renderer& renderer, float ox, float oy, float ts);
    void RenderVisionCones(lightfeather::Renderer& renderer, float ox, float oy, float ts);
    void RenderMinimap(lightfeather::Renderer& renderer);
    lightfeather::Vec2 WorldToScreen(const lightfeather::Vec2& world, float ox, float oy, float ts) const;

    // ui (game_ui.cpp)
    void RenderHUD(lightfeather::Renderer& renderer);
    void RenderSplash(lightfeather::Renderer& renderer);
    void RenderMenu(lightfeather::Renderer& renderer);
    void RenderSettings(lightfeather::Renderer& renderer);
    void RenderControls(lightfeather::Renderer& renderer);
    void RenderPause(lightfeather::Renderer& renderer);
    void RenderGameOver(lightfeather::Renderer& renderer);
    void RenderVictory(lightfeather::Renderer& renderer);
    void RenderEndScreen(lightfeather::Renderer& renderer, const char* title, float titleSize,
                         const lightfeather::Color& titleColor, const char* status,
                         const lightfeather::Color& scoreColor);
    void DrawBigText(lightfeather::Renderer& renderer, const char* text, float cx, float cy,
                     float blockSize, const lightfeather::Color& color);
    void DrawTextAt(lightfeather::Renderer& renderer, const char* text, float x, float y,
                    int pixelHeight, const lightfeather::Color& color);
    void DrawNumber(lightfeather::Renderer& renderer, int value, float x, float y,
                    int pixelHeight, const lightfeather::Color& color);
    void DrawGlowText(lightfeather::Renderer& renderer, const char* text, float cx, float cy,
                      float blockSize, const lightfeather::Color& color);
    lightfeather::ui::Font& FontForHeight(int pixelHeight);
    lightfeather::ui::NavState MakeNavState() const;

    int m_width = 1280;
    int m_height = 720;
    Screen m_screen = Screen::Splash;
    Screen m_lastScreen = Screen::Splash;

    // Map
    std::vector<Tile> m_map;
    std::vector<uint8_t> m_seen;     // fog of war: 0 hidden, 1 seen, 2 visible
    int m_mapW = game::Rules::kMapW;
    int m_mapH = game::Rules::kMapH;
    int m_floor = 1;
    int m_maxFloors = game::Rules::kMaxFloors;

    // Player
    lightfeather::Vec2 m_playerPos{};
    lightfeather::Vec2 m_playerFacing{ 0.0f, -1.0f };
    float m_playerAngle = -1.5707963f; // facing up
    int m_hp = 4;
    int m_maxHp = 4;
    int m_gold = 0;
    int m_highScore = 0;
    int m_bestFloor = 0;
    bool m_sneaking = false;
    bool m_playerHidden = false;
    float m_damageCooldown = 0.0f;
    bool m_onExit = false;

    // Entities
    std::vector<Guard> m_guards;
    std::vector<LootItem> m_loot;
    std::vector<Medkit> m_medkits;
    std::vector<FloatText> m_floatTexts;
    lightfeather::Vec2 m_exitPos{};

    // Flow
    bool m_wantsQuit = false;
    float m_floorIntroTimer = 0.0f;
    float m_endScreenTimer = 0.0f;
    float m_splashTimer = 0.0f;
    float m_blinkTimer = 0.0f;
    float m_time = 0.0f;

    // Settings
    Difficulty m_difficulty = game::kDefaultSettings.difficulty;
    bool m_showMinimap = game::kDefaultSettings.showMinimap;
    bool m_showFov = game::kDefaultSettings.showFov;
    bool m_vsync = game::kDefaultSettings.vsync;
    bool m_lowLatency = game::kDefaultSettings.lowLatency;
    bool m_musicEnabled = game::kDefaultSettings.musicEnabled;
    float m_musicVolume = game::kDefaultSettings.musicVolume;
    int m_vibrationLevel = game::kDefaultSettings.vibrationLevel;
    int m_settingsTab = 0;
    lightfeather::Input::ActionId m_rebindAction = 0;
    bool m_capturingRebind = false;

    // Vibration
    float m_vibrationTimer = 0.0f;
    bool m_vibrationActive = false;

    // Config / UI
    lightfeather::Engine* m_engine = nullptr;
    lightfeather::DataStore m_config;
    bool m_configSavePending = false;
    float m_configSaveTimer = 0.0f;
    float m_configCheckTimer = 0.0f;

    std::unordered_map<int, std::unique_ptr<lightfeather::ui::Font>> m_fonts;
    std::unique_ptr<lightfeather::ui::RendererCanvas> m_canvas;
    std::unique_ptr<lightfeather::ui::Ui> m_ui;
    bool m_navUp = false, m_navDown = false, m_navLeft = false, m_navRight = false;
    bool m_navAccept = false, m_navCancel = false;
    bool m_gameplayContext = false;

    game::Audio m_audio;
    std::mt19937 m_rng{ std::random_device{}() };
};




