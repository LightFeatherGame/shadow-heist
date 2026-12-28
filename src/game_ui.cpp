#include "stealth_game.h"
#include <algorithm>
#include <cstdio>
#include <cmath>

using namespace lightfeather;
namespace col = game::Colors;
namespace txt = game::Text;
namespace lay = game::Layout;

static float ClampF(float v, float lo, float hi) { return (std::max)(lo, (std::min)(v, hi)); }

ui::Font& StealthGame::FontForHeight(int pixelHeight) {
    int h = static_cast<int>(ClampF(static_cast<float>(pixelHeight), static_cast<float>(lay::kFontMinHeight), static_cast<float>(lay::kFontMaxHeight)));
    auto it = m_fonts.find(h);
    if (it != m_fonts.end()) return *it->second;
    auto font = std::make_unique<ui::Font>(h);
    ui::Font& ref = *font;
    m_fonts.emplace(h, std::move(font));
    return ref;
}

ui::NavState StealthGame::MakeNavState() const {
    ui::NavState n;
    n.up = m_navUp;
    n.down = m_navDown;
    n.left = m_navLeft;
    n.right = m_navRight;
    n.accept = m_navAccept;
    n.cancel = m_navCancel;
    return n;
}

void StealthGame::DrawTextAt(Renderer& renderer, const char* text, float x, float y,
                             int pixelHeight, const Color& color) {
    EnsureUi(renderer);
    FontForHeight(pixelHeight).Draw(*m_canvas, text, x, y, color);
}

void StealthGame::DrawNumber(Renderer& renderer, int value, float x, float y,
                             int pixelHeight, const Color& color) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d", value);
    DrawTextAt(renderer, buf, x, y, pixelHeight, color);
}

void StealthGame::DrawBigText(Renderer& renderer, const char* text, float cx, float cy,
                              float blockSize, const Color& color) {
    (void)renderer;
    int px = static_cast<int>(blockSize * lay::kBlockToPixelRatio);
    px = (std::max)(lay::kFontMinHeight, (std::min)(lay::kFontMaxHeight, px));
    ui::Font& font = FontForHeight(px);
    float w = font.Measure(text);
    font.Draw(*m_canvas, text, cx - w * 0.5f, cy - px * 0.5f, color);
}

void StealthGame::DrawGlowText(Renderer& renderer, const char* text, float cx, float cy,
                               float blockSize, const Color& color) {
    Color glow = col::kUiGlow;
    glow.a = lay::kGlowAlpha;
    DrawBigText(renderer, text, cx + lay::kGlowOffset, cy + lay::kGlowOffset, blockSize, glow);
    DrawBigText(renderer, text, cx, cy, blockSize, color);
}

void StealthGame::RenderHUD(Renderer& renderer) {
    const float hudH = lay::kHudHeight;
    renderer.DrawRect(0.0f, 0.0f, static_cast<float>(m_width), hudH, col::kHudBar);
    renderer.DrawRect(0.0f, hudH - 2.0f, static_cast<float>(m_width), 2.0f, col::kUiAccent);

    const float yLabel = 6.0f;
    const float yValue = 20.0f;
    DrawTextAt(renderer, txt::kFloorLabel, lay::kHudPadX, yLabel, 12, col::kHudDim);
    char floorBuf[32];
    std::snprintf(floorBuf, sizeof(floorBuf), "%d / %d", m_floor, m_maxFloors);
    DrawTextAt(renderer, floorBuf, lay::kHudPadX, yValue, 18, col::kHudText);

    DrawTextAt(renderer, txt::kGoldLabel, lay::kHudPadX + 140.0f, yLabel, 12, col::kHudDim);
    char goldBuf[32];
    std::snprintf(goldBuf, sizeof(goldBuf), "%d", m_gold);
    DrawTextAt(renderer, goldBuf, lay::kHudPadX + 140.0f, yValue, 18, col::kGold);

    DrawTextAt(renderer, txt::kHpLabel, lay::kHudPadX + 260.0f, yLabel, 12, col::kHudDim);
    // hearts/blocks
    for (int i = 0; i < m_maxHp; ++i) {
        Color c = (i < m_hp) ? col::kHpFull : col::kHpEmpty;
        renderer.DrawRect(lay::kHudPadX + 260.0f + i * 18.0f, yValue + 2.0f, 14.0f, 14.0f, c);
    }

    // stealth status
    const char* status = m_playerHidden ? txt::kHiddenLabel : txt::kSeenLabel;
    Color statusColor = m_playerHidden ? col::kMedkit : col::kHudWarn;
    DrawTextAt(renderer, status, lay::kHudPadX + 420.0f, yValue, 16, statusColor);

    // alert indicator (max guard state)
    int worst = 0;
    for (const auto& g : m_guards) worst = (std::max)(worst, static_cast<int>(g.state));
    if (worst == 2) {
        DrawTextAt(renderer, txt::kAlertLabel, lay::kHudPadX + 520.0f, yValue, 16, col::kGuardAlert);
    } else if (worst == 1) {
        DrawTextAt(renderer, "SUSPICIOUS", lay::kHudPadX + 520.0f, yValue, 16, col::kGuardSus);
    }

    // controls hint right side
    DrawTextAt(renderer, txt::kSneakHint, static_cast<float>(m_width) - 520.0f, yValue, 12, col::kHudDim);
}

void StealthGame::RenderSplash(Renderer& renderer) {
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0.02f, 0.03f, 0.05f, 1.0f});
    DrawGlowText(renderer, txt::kGameTitle, m_width * 0.5f, m_height * 0.38f, 8.5f, col::kTitle);
    DrawBigText(renderer, txt::kTagline, m_width * 0.5f, m_height * 0.50f, 3.2f, col::kTitleDim);
    DrawTextAt(renderer, txt::kEngineCredit, m_width * 0.5f - 140.0f, m_height * 0.62f, 16, col::kHudDim);

    float blink = std::fmod(m_blinkTimer, 1.0f);
    if (blink < 0.7f) {
        DrawTextAt(renderer, txt::kPressEnter, m_width * 0.5f - 60.0f, m_height * 0.78f, 20, col::kHudText);
    }
}

void StealthGame::RenderMenu(Renderer& renderer) {
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0.03f, 0.04f, 0.07f, 1.0f});
    DrawGlowText(renderer, txt::kGameTitle, m_width * 0.5f, 110.0f, 7.0f, col::kTitle);
    DrawBigText(renderer, txt::kTagline, m_width * 0.5f, 165.0f, 3.0f, col::kTitleDim);

    EnsureUi(renderer);
    m_ui->BeginFrame(MakeNavState());
    const float panelW = 420.0f;
    const float panelX = m_width * 0.5f - panelW * 0.5f;
    const float panelY = 250.0f;
    m_ui->Panel(panelX - 20.0f, panelY - 24.0f, panelW + 40.0f, 260.0f);
    m_ui->BeginColumn(panelX, panelY, panelW);

    if (m_ui->Button(txt::kStartRun)) {
        NewRun();
        m_screen = Screen::Playing;
    }
    if (m_ui->Button(txt::kSettings)) {
        m_screen = Screen::Settings;
    }
    if (m_ui->Button(txt::kControls)) {
        m_screen = Screen::Controls;
    }
    if (m_ui->Button(txt::kExit)) {
        m_wantsQuit = true;
    }

    m_ui->EndFrame();
    DrawTextAt(renderer, txt::kMenuHint, m_width * 0.5f - 190.0f, (float)m_height - 60.0f, 14, col::kHudDim);
}

void StealthGame::RenderSettings(Renderer& renderer) {
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0.03f, 0.04f, 0.07f, 1.0f});
    DrawGlowText(renderer, txt::kSettings, m_width * 0.5f, 85.0f, 6.0f, col::kTitle);
    DrawTextAt(renderer, txt::kSettingsSub, m_width * 0.5f - 70.0f, 130.0f, 16, col::kHudDim);

    EnsureUi(renderer);
    m_ui->BeginFrame(MakeNavState());
    const float panelW = 560.0f;
    const float panelX = m_width * 0.5f - panelW * 0.5f;
    const float panelY = 178.0f;
    m_ui->Panel(panelX - 16.0f, panelY - 20.0f, panelW + 32.0f, 450.0f);
    m_ui->BeginColumn(panelX, panelY, panelW);

    m_ui->Tabs(game::kSettingsTabs, 2, m_settingsTab);
    m_ui->Spacing(10.0f);

    if (m_settingsTab == 0) {
        int diff = static_cast<int>(m_difficulty);
        if (m_ui->Option(txt::kDifficultyLabel, diff, game::kDifficultyLabels, 3)) {
            m_difficulty = static_cast<Difficulty>(diff);
            RequestConfigSave();
        }
        if (m_ui->Toggle(txt::kMinimapLabel, m_showMinimap)) RequestConfigSave();
        if (m_ui->Toggle(txt::kFovLabel, m_showFov)) RequestConfigSave();
        if (m_ui->Toggle(txt::kMusicLabel, m_musicEnabled)) {
            ApplyAudioSettings();
            RequestConfigSave();
        }
        if (m_ui->SliderFloat(txt::kMusicVolLabel, m_musicVolume, 0.0f, 1.0f)) {
            ApplyAudioSettings();
            RequestConfigSave();
        }
        int vib = m_vibrationLevel;
        if (m_ui->Option(txt::kVibrationLabel, vib, game::kVibrationLabels, game::kVibrationLevelCount)) {
            m_vibrationLevel = vib;
            RequestConfigSave();
        }
    } else {
        if (m_ui->Toggle(txt::kVSyncLabel, m_vsync)) {
            if (m_engine) m_engine->SetVSync(m_vsync);
            RequestConfigSave();
        }
        if (m_ui->Toggle(txt::kLowLatencyLabel, m_lowLatency)) {
            if (m_engine) m_engine->SetLowLatency(m_lowLatency);
            RequestConfigSave();
        }
    }

    m_ui->Spacing(10.0f);
    m_ui->Separator();
    m_ui->Spacing(6.0f);
    if (m_ui->Button(txt::kResetDefaults)) {
        ResetSettings(m_engine->GetInput());
    }
    if (m_ui->Button(txt::kBack) || m_navCancel) {
        m_screen = Screen::Menu;
    }
    m_ui->EndFrame();

    DrawTextAt(renderer, txt::kSettingsHint, m_width * 0.5f - 220.0f, (float)m_height - 52.0f, 14, col::kHudDim);
}

void StealthGame::RenderControls(Renderer& renderer) {
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0.03f, 0.04f, 0.07f, 1.0f});
    DrawGlowText(renderer, txt::kControls, m_width * 0.5f, 85.0f, 6.0f, col::kTitle);

    EnsureUi(renderer);
    // While capturing a new binding, the controls underneath must not react to input.
    m_ui->SetEnabled(!m_capturingRebind);
    m_ui->BeginFrame(MakeNavState());
    const float panelW = 620.0f;
    const float panelX = m_width * 0.5f - panelW * 0.5f;
    const float panelY = 150.0f;
    m_ui->Panel(panelX - 16.0f, panelY - 20.0f, panelW + 32.0f, 430.0f);
    m_ui->BeginColumn(panelX, panelY, panelW);

    Input& input = m_engine->GetInput();
    InputContext* play = input.GetContext("gameplay");
    for (int i = 0; i < game::Bindings::kControlRowCount; ++i) {
        const auto& row = game::Bindings::kControlRows[i];
        // show first binding
        const char* bindName = txt::kNoBinding;
        if (play) {
            const auto& binds = play->GetBindings(game::Aid(row.action));
            if (!binds.empty()) bindName = game::BindingLabel(binds.front());
        }
        char label[96];
        std::snprintf(label, sizeof(label), "%s : %s", row.label, bindName);
        if (m_ui->Button(label, ui::Align::Left)) {
            m_capturingRebind = true;
            m_rebindAction = game::Aid(row.action);
            // Discard buffered events (the click/Enter that activated this row),
            // so capture starts from the next key/mouse/gamepad press.
            input.ClearEvents();
        }
    }

    m_ui->Spacing(8.0f);
    m_ui->Separator();
    if (m_ui->Button(txt::kResetKeys)) {
        game::SetupBindings(input); // clears and pushes "menu"
        m_gameplayContext = false;
        input.SaveBindings(game::Files::kBindings);
    }
    if (m_ui->Button(txt::kBack)) {
        m_screen = Screen::Menu;
    }
    m_ui->EndFrame();
    m_ui->SetEnabled(true);

    if (m_capturingRebind) {
        // overlay
        renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0,0,0,0.6f});
        m_ui->BeginFrame({});
        m_ui->BeginModal(520.0f, 140.0f);
        m_ui->Label(txt::kRebindPrompt1, ui::Align::Center);
        m_ui->LabelDim(txt::kRebindPrompt2, ui::Align::Center);
        m_ui->EndModal();
        m_ui->EndFrame();

        // capture
        Input::Binding out{};
        if (input.CaptureBinding(out)) {
            // ignore escape as cancel
            if (!(out.source == Input::Binding::Source::Key && out.code == VK_ESCAPE)) {
                InputContext* playCtx = input.GetContext("gameplay");
                if (playCtx) {
                    playCtx->SetBindings(m_rebindAction, { out });
                    input.SaveBindings(game::Files::kBindings);
                }
            }
            m_capturingRebind = false;
        }
    } else if (m_navCancel) {
        m_screen = Screen::Menu;
    }

    DrawTextAt(renderer, txt::kControlsHint, m_width * 0.5f - 140.0f, (float)m_height - 52.0f, 14, col::kHudDim);
}

void StealthGame::RenderPause(Renderer& renderer) {
    RenderWorld(renderer);
    RenderHUD(renderer);
    RenderMinimap(renderer);
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, col::kOverlay);

    EnsureUi(renderer);
    m_ui->BeginFrame(MakeNavState());
    m_ui->BeginModal(440.0f, 300.0f);
    m_ui->Label(txt::kPaused, ui::Align::Center);
    char stats[96];
    std::snprintf(stats, sizeof(stats), txt::kPauseStats, m_gold, m_floor, m_hp);
    m_ui->LabelDim(stats, ui::Align::Center);
    m_ui->Spacing(10.0f);
    if (m_ui->Button(txt::kResume, ui::Align::Center)) {
        m_screen = Screen::Playing;
    }
    if (m_ui->Button(txt::kRestart, ui::Align::Center)) {
        NewRun();
        m_screen = Screen::Playing;
    }
    if (m_ui->Button(txt::kQuitToMenu, ui::Align::Center)) {
        m_screen = Screen::Menu;
    }
    m_ui->EndModal();
    m_ui->EndFrame();
}

void StealthGame::RenderEndScreen(Renderer& renderer, const char* title, float titleSize,
                                  const Color& titleColor, const char* status,
                                  const Color& scoreColor) {
    RenderWorld(renderer);
    RenderHUD(renderer);
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{0,0,0,0.62f});
    DrawGlowText(renderer, title, m_width * 0.5f, m_height * 0.32f, titleSize, titleColor);
    DrawTextAt(renderer, status, m_width * 0.5f - 160.0f, m_height * 0.42f, 18, col::kHudDim);

    char scoreBuf[64]; std::snprintf(scoreBuf, sizeof(scoreBuf), txt::kScoreLine, m_gold);
    char bestBuf[64];  std::snprintf(bestBuf, sizeof(bestBuf), txt::kBestLine, m_highScore);
    DrawTextAt(renderer, scoreBuf, m_width * 0.5f - 60.0f, m_height * 0.50f, 24, scoreColor);
    DrawTextAt(renderer, bestBuf,  m_width * 0.5f - 50.0f, m_height * 0.56f, 18, col::kHudDim);

    if (m_endScreenTimer <= 0.0f) {
        EnsureUi(renderer);
        m_ui->BeginFrame(MakeNavState());
        m_ui->BeginModal(420.0f, 180.0f);
        if (m_ui->Button(txt::kPlayAgain, ui::Align::Center)) { NewRun(); m_screen = Screen::Playing; }
        if (m_ui->Button(txt::kQuitToMenu, ui::Align::Center)) { m_screen = Screen::Menu; }
        m_ui->EndModal();
        m_ui->EndFrame();
    }
}

void StealthGame::RenderGameOver(Renderer& renderer) {
    char status[96];
    std::snprintf(status, sizeof(status), txt::kCaughtStatus, m_floor);
    RenderEndScreen(renderer, txt::kGameOver, 7.5f, col::kGuardAlert, status, col::kHudText);
}

void StealthGame::RenderVictory(Renderer& renderer) {
    RenderEndScreen(renderer, txt::kVictory, 6.5f, col::kExit, txt::kWinStatus, col::kGold);
}



