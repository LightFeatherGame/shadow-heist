#include "stealth_game.h"
#include <chrono>
#include <algorithm>

using namespace lightfeather;
namespace tmg = game::Timing;

void StealthGame::Initialize(Engine& engine) {
    m_engine = &engine;
    m_width = engine.Width();
    m_height = engine.Height();
    m_gameplayContext = false;

    const auto seed = static_cast<uint32_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    m_rng.seed(seed);

    LoadConfig();
    game::SetupBindings(engine.GetInput());
    ApplyInputSettings(engine.GetInput());
    engine.GetInput().LoadBindings(game::Files::kBindings);
    engine.SetLowLatency(m_lowLatency);
    engine.SetVSync(m_vsync);

    m_screen = Screen::Splash;
    m_splashTimer = 0.0f;
    m_blinkTimer = 0.0f;
    m_time = 0.0f;
    m_endScreenTimer = tmg::kEndScreenLockoutSeconds;

    SaveConfig();
}

void StealthGame::OnResize(int width, int height) {
    m_width = width;
    m_height = height;
}

void StealthGame::Update(float dt, Input& input) {
    if (dt > tmg::kMaxDeltaSeconds) dt = tmg::kMaxDeltaSeconds;
    m_time += dt;
    m_blinkTimer += dt;
    if (m_ui) m_ui->SetTime(m_blinkTimer);

    SyncInputContext(input);

    // vibration timer
    if (m_vibrationTimer > 0.0f) {
        m_vibrationTimer -= dt;
        if (m_vibrationTimer <= 0.0f && m_vibrationActive) {
            StopVibration(input);
        }
    }
    if ((m_screen == Screen::GameOver || m_screen == Screen::Victory) && m_vibrationActive) {
        StopVibration(input);
    }

    if (m_screen == Screen::GameOver || m_screen == Screen::Victory) {
        if (m_endScreenTimer > 0.0f) m_endScreenTimer -= dt;
    } else {
        m_endScreenTimer = tmg::kEndScreenLockoutSeconds;
    }

    // config hot reload
    m_configCheckTimer += dt;
    if (m_configCheckTimer >= tmg::kConfigPollSeconds) {
        m_configCheckTimer = 0.0f;
        if (m_config.ReloadIfChanged(game::Files::kConfigText)) {
            ApplyConfigValues();
            ApplyInputSettings(input);
            if (m_engine) { m_engine->SetVSync(m_vsync); m_engine->SetLowLatency(m_lowLatency); }
        }
    }
    if (m_configSavePending) {
        m_configSaveTimer -= dt;
        if (m_configSaveTimer <= 0.0f) SaveConfig();
    }

    // nav state (for UI screens)
    const auto aUp = game::Aid(GameAction::MoveUp);
    const auto aDown = game::Aid(GameAction::MoveDown);
    const auto aLeft = game::Aid(GameAction::MoveLeft);
    const auto aRight = game::Aid(GameAction::MoveRight);
    m_navUp = input.ActionPressed(aUp) || input.ActionRepeated(aUp, 0.35f, 0.10f);
    m_navDown = input.ActionPressed(aDown) || input.ActionRepeated(aDown, 0.35f, 0.10f);
    m_navLeft = input.ActionPressed(aLeft) || input.ActionRepeated(aLeft, 0.40f, 0.16f);
    m_navRight = input.ActionPressed(aRight) || input.ActionRepeated(aRight, 0.40f, 0.16f);
    m_navAccept = input.ActionPressed(game::Aid(GameAction::Confirm));
    m_navCancel = input.ActionPressed(game::Aid(GameAction::Cancel));

    // Music crossfade: ALERT rises when guards notice the player.
    float alertTarget = 0.0f;
    if (m_screen == Screen::Playing || m_screen == Screen::Paused || m_screen == Screen::GameOver) {
        for (const auto& g : m_guards) {
            if (g.state == GuardState::Alert) { alertTarget = 1.0f; break; }
            if (g.state == GuardState::Suspicious) alertTarget = (std::max)(alertTarget, 0.65f);
        }
    }
    m_audio.Update(dt, alertTarget);
    switch (m_screen) {
    case Screen::Splash:
        m_splashTimer += dt;
        if (m_navAccept || m_splashTimer > tmg::kSplashSeconds) {
            m_screen = Screen::Menu;
            m_navAccept = false;
            m_navUp = m_navDown = m_navLeft = m_navRight = false;
        }
        break;
    case Screen::Menu:
        // handled in RenderMenu via UI
        if (m_navCancel) { /* no-op on main menu */ m_navCancel = false; }
        break;
    case Screen::Settings:
        // handled in RenderSettings
        break;
    case Screen::Controls:
        // handled in RenderControls
        break;
    case Screen::Playing:
        if (m_navCancel && !m_capturingRebind) {
            m_screen = Screen::Paused;
            m_navCancel = false;
            StopVibration(input);
            break;
        }
        if (m_floorIntroTimer > 0.0f) {
            m_floorIntroTimer -= dt;
            // allow movement during intro? let's allow
        }
        UpdatePlaying(dt, input);
        // if UpdatePlaying triggered game over/victory, screen changed
        break;
    case Screen::Paused:
        if (m_navCancel) {
            m_screen = Screen::Playing;
            m_navCancel = false;
        }
        break;
    case Screen::GameOver:
    case Screen::Victory:
        // handled in RenderEndScreen
        break;
    }
}

void StealthGame::Render(Renderer& renderer) {
    EnsureUi(renderer);
    renderer.BeginFrame(game::Colors::kBg);

    // Music crossfade: ALERT rises when guards notice the player.
    float alertTarget = 0.0f;
    if (m_screen == Screen::Playing || m_screen == Screen::Paused || m_screen == Screen::GameOver) {
        for (const auto& g : m_guards) {
            if (g.state == GuardState::Alert) { alertTarget = 1.0f; break; }
            if (g.state == GuardState::Suspicious) alertTarget = (std::max)(alertTarget, 0.65f);
        }
    }
    m_audio.Update(dt, alertTarget);
    switch (m_screen) {
    case Screen::Splash:
        RenderSplash(renderer);
        break;
    case Screen::Menu:
        RenderMenu(renderer);
        break;
    case Screen::Settings:
        RenderSettings(renderer);
        break;
    case Screen::Controls:
        RenderControls(renderer);
        break;
    case Screen::Playing:
        RenderWorld(renderer);
        RenderHUD(renderer);
        RenderMinimap(renderer);
        break;
    case Screen::Paused:
        RenderPause(renderer);
        break;
    case Screen::GameOver:
        RenderGameOver(renderer);
        break;
    case Screen::Victory:
        RenderVictory(renderer);
        break;
    }

    renderer.EndFrame();
}





