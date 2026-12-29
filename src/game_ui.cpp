#include "stealth_game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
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

    const float yLabel = 5.0f;
    const float yValue = 19.0f;
    const auto& bd = game::BiomeDefs(m_biome);

    // Floor + biome
    DrawTextAt(renderer, txt::kFloorLabel, lay::kHudPadX, yLabel, 11, col::kHudDim);
    char floorBuf[48];
    std::snprintf(floorBuf, sizeof(floorBuf), "%d/%d %s", m_floor, m_maxFloors, bd.name);
    DrawTextAt(renderer, floorBuf, lay::kHudPadX, yValue, 16, col::kHudText);

    // Gold
    const float xGold = 176.0f;
    DrawTextAt(renderer, txt::kGoldLabel, xGold, yLabel, 11, col::kHudDim);
    char goldBuf[32];
    std::snprintf(goldBuf, sizeof(goldBuf), "%d", m_gold);
    DrawTextAt(renderer, goldBuf, xGold, yValue, 16, col::kGold);

    // HP
    const float xHp = 250.0f;
    DrawTextAt(renderer, txt::kHpLabel, xHp, yLabel, 11, col::kHudDim);
    for (int i = 0; i < m_maxHp; ++i) {
        Color c = (i < m_hp) ? col::kHpFull : col::kHpEmpty;
        renderer.DrawRect(xHp + i * 15.0f, yValue + 2.0f, 11.0f, 12.0f, c);
    }

    // Detection meter (max guard suspicion + worst state colour)
    float maxSus = 0.0f;
    int worst = 0;
    for (const auto& g : m_guards) {
        if (g.suspicion > maxSus) maxSus = g.suspicion;
        worst = (std::max)(worst, static_cast<int>(g.state));
    }
    const float xDet = 348.0f;
    const float barW = 124.0f;
    Color detCol = col::kDetHidden;
    const char* detLabel = txt::kHiddenLabel;
    if (worst >= static_cast<int>(GuardState::Alert)) { detCol = col::kDetAlert; detLabel = txt::kChaseLabel; }
    else if (worst == static_cast<int>(GuardState::Searching)) { detCol = col::kDetSearch; detLabel = txt::kSearchingLabel; }
    else if (worst == static_cast<int>(GuardState::Suspicious)) { detCol = col::kDetNotice; detLabel = txt::kNoticedLabel; }
    else if (!m_playerHidden) { detCol = col::kDetInLight; detLabel = txt::kInLightLabel; }
    DrawTextAt(renderer, txt::kDetectionLabel, xDet, yLabel, 11, col::kHudDim);
    renderer.DrawRect(xDet, yValue + 4.0f, barW, 9.0f, Color{ 0.12f, 0.14f, 0.18f, 1.0f });
    renderer.DrawRect(xDet, yValue + 4.0f, barW * ClampF(maxSus, 0.0f, 1.0f), 9.0f, detCol);
    DrawTextAt(renderer, detLabel, xDet + barW + 8.0f, yValue, 13, detCol);

    // Stones
    const float xStones = 600.0f;
    DrawTextAt(renderer, txt::kStonesLabel, xStones, yLabel, 11, col::kHudDim);
    char stBuf[32];
    std::snprintf(stBuf, sizeof(stBuf), "x%d", m_stones);
    DrawTextAt(renderer, stBuf, xStones, yValue, 16, col::kStone);

    // Key
    const float xKey = 678.0f;
    DrawTextAt(renderer, txt::kKeyLabel, xKey, yLabel, 11, col::kHudDim);
    Color keyCol = col::kHudDim;
    const char* keyStr = txt::kKeyNotNeeded;
    if (m_needKey) {
        if (m_hasKey) { keyStr = txt::kKeyHave; keyCol = col::kKey; }
        else { keyStr = txt::kKeyNeeded; keyCol = col::kLockedExit; }
    }
    DrawTextAt(renderer, keyStr, xKey, yValue, 14, keyCol);

    // Disguise slot: icon + timer bar (or READY / NONE)
    const float xDisg = 752.0f;
    DrawTextAt(renderer, txt::kDisguiseLabel, xDisg, yLabel, 11, col::kHudDim);
    {
        const bool active = m_disguiseActive;
        const bool owned = (m_disguiseOwned != DisguiseKind::None);
        Color ic = (active || owned) ? col::kDisguise : col::kHudDim;
        // small uniform icon: cap + shoulders + torso
        renderer.DrawRect(xDisg, yValue + 3.0f, 16.0f, 4.0f, ic);
        renderer.DrawRect(xDisg + 2.0f, yValue + 6.0f, 12.0f, 10.0f, ic);
        renderer.DrawRect(xDisg + 4.0f, yValue, 8.0f, 3.0f, active ? col::kDisguiseCap : col::kHudDim);
        if (active) {
            const float bx = xDisg + 22.0f;
            const float bw = 82.0f;
            const float by = yValue + 6.0f;
            renderer.DrawRect(bx, by, bw, 8.0f, Color{ 0.12f, 0.14f, 0.18f, 1.0f });
            float frac = ClampF(m_disguiseTimer / game::Rules::kDisguiseDuration, 0.0f, 1.0f);
            Color barCol = col::kDisguise;
            if (m_disguiseBreakTimer > 0.0f) {
                float f = std::fmod(m_time, 0.16f) < 0.08f ? 1.0f : 0.55f;
                barCol = Color{ col::kDisguiseBroke.r, col::kDisguiseBroke.g, col::kDisguiseBroke.b, f };
                frac = 1.0f;
            } else if (m_disguiseTimer <= game::Rules::kDisguiseTickWindow) {
                float p = 0.5f + 0.5f * std::sin(m_time * 14.0f);
                barCol = Color{ col::kAlarm.r, col::kAlarm.g, col::kAlarm.b, 0.65f + 0.35f * p };
            }
            renderer.DrawRect(bx, by, bw * frac, 8.0f, barCol);
            char tb[24];
            std::snprintf(tb, sizeof(tb), "%.1fs", (std::max)(0.0f, m_disguiseTimer));
            DrawTextAt(renderer, tb, bx + bw + 6.0f, yValue + 1.0f, 13, barCol);
        } else {
            DrawTextAt(renderer, owned ? txt::kDisguiseReady : txt::kDisguiseNone,
                       xDisg + 22.0f, yValue + 1.0f, 13, owned ? col::kDisguise : col::kHudDim);
        }
    }

    // Right hint
    const char* hint = txt::kSneakHint;
    float hw = FontForHeight(11).Measure(hint);
    DrawTextAt(renderer, hint, static_cast<float>(m_width) - hw - 14.0f, yValue + 2.0f, 11, col::kHudDim);

    // Objective panel in the left margin under the HUD.
    const float px = 14.0f;
    float py = hudH + 14.0f;
    renderer.DrawRect(px - 5.0f, py - 8.0f, 190.0f, 164.0f, Color{ 0.02f, 0.03f, 0.05f, 0.74f });
    {
        const ZoneTag zone = ZoneAt(m_playerPos);
        Color zoneCol = col::kZonePublicText;
        if (zone == ZoneTag::Patrol) zoneCol = col::kZonePatrolText;
        else if (zone == ZoneTag::Restricted) zoneCol = col::kZoneRestrictedText;
        DrawTextAt(renderer, txt::kZoneLabel, px, py, 11, col::kHudDim);
        DrawTextAt(renderer, txt::kZoneNames[static_cast<int>(zone)], px + 44.0f, py - 1.0f, 13, zoneCol);
        py += 17.0f;
    }
    DrawTextAt(renderer, txt::kObjectiveLabel, px, py, 11, col::kHudDim);
    py += 15.0f;
    DrawTextAt(renderer, ObjectiveTitle(), px, py, 14, col::kHudAccent);
    py += 18.0f;
    if (m_objective == Objective::StealRelic) {
        DrawTextAt(renderer, m_relic.taken ? "RELIC: TAKEN" : "RELIC: NOT TAKEN", px, py, 12,
                   m_relic.taken ? col::kRelic : col::kHudDim);
        py += 15.0f;
    } else if (m_objective == Objective::Rescue) {
        DrawTextAt(renderer, m_npc.freed ? "PRISONER: FREED" : "PRISONER: TIED", px, py, 12,
                   m_npc.freed ? col::kNpcBody : col::kHudDim);
        py += 15.0f;
    } else if (m_objective == Objective::Ghost) {
        DrawTextAt(renderer, m_floorDetected ? "GHOST: FAILED" : "GHOST: CLEAN", px, py, 12,
                   m_floorDetected ? col::kLockedExit : col::kDetHidden);
        py += 15.0f;
    }
    if (m_needKey) {
        DrawTextAt(renderer, m_hasKey ? "KEY: STOLEN" : "KEY: LOCKED", px, py, 12,
                   m_hasKey ? col::kKey : col::kLockedExit);
        py += 15.0f;
    }
    if (m_alarmActive) {
        char al[48];
        std::snprintf(al, sizeof(al), "ALARM %.1fs", (std::max)(0.0f, m_alarmTimer));
        DrawTextAt(renderer, al, px, py, 12, col::kAlarm);
        py += 15.0f;
    } else if (m_alarmStrikes > 0) {
        char al[48];
        std::snprintf(al, sizeof(al), "ALARM STRIKES %d", m_alarmStrikes);
        DrawTextAt(renderer, al, px, py, 12, col::kHudWarn);
        py += 15.0f;
    }
    py += 2.0f;
    DrawTextAt(renderer, txt::kMutatorsLabel, px, py, 10, col::kHudDim);
    py += 13.0f;
    for (int i = 0; i < static_cast<int>(Mutator::Count); ++i) {
        if (!HasMutator(static_cast<Mutator>(i))) continue;
        DrawTextAt(renderer, kMutatorDefs[i].name, px, py, 11, col::kHudWarn);
        py += 13.0f;
    }

    // Context hint (locked exit, no stones, pickpocket, ...)
    if (m_hintTimer > 0.0f && !m_hintText.empty()) {
        float w = FontForHeight(16).Measure(m_hintText.c_str());
        float a = ClampF(m_hintTimer / 0.4f, 0.0f, 1.0f);
        Color hc = col::kHudText; hc.a = a;
        DrawTextAt(renderer, m_hintText.c_str(), (static_cast<float>(m_width) - w) * 0.5f, hudH + 12.0f, 16, hc);
    }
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
    const float panelY = 236.0f;
    m_ui->Panel(panelX - 20.0f, panelY - 24.0f, panelW + 40.0f, 304.0f);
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
    if (m_ui->Button(txt::kArmory)) {
        m_screen = Screen::Armory;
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
    const float panelY = 132.0f;
    m_ui->Panel(panelX - 16.0f, panelY - 20.0f, panelW + 32.0f, 492.0f);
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

void StealthGame::RenderArmory(Renderer& renderer) {
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{ 0.03f, 0.04f, 0.07f, 1.0f });
    DrawGlowText(renderer, txt::kArmory, m_width * 0.5f, 72.0f, 6.0f, col::kTitle);
    DrawTextAt(renderer, txt::kArmorySub, m_width * 0.5f - 190.0f, 116.0f, 14, col::kHudDim);
    char bank[128];
    std::snprintf(bank, sizeof(bank), "BANKED GOLD: %d    RUNS: %d", m_metaGold, m_runs);
    DrawTextAt(renderer, bank, m_width * 0.5f - 140.0f, 140.0f, 16, col::kGold);

    EnsureUi(renderer);
    m_ui->BeginFrame(MakeNavState());
    const float panelW = 640.0f;
    const float panelX = m_width * 0.5f - panelW * 0.5f;
    const float panelY = 180.0f;
    m_ui->Panel(panelX - 16.0f, panelY - 16.0f, panelW + 32.0f, 430.0f);
    m_ui->BeginColumn(panelX, panelY, panelW);
    for (int i = 0; i < static_cast<int>(Gadget::Count); ++i) {
        const auto& gd = kGadgetDefs[i];
        bool unlocked = (m_unlockedGadgets & (1u << static_cast<unsigned>(i))) != 0;
        bool selected = (m_selectedGadget == i);
        char label[180];
        if (selected) std::snprintf(label, sizeof(label), "%s  [EQUIPPED - ENTER TO UNEQUIP]", gd.name);
        else if (unlocked) std::snprintf(label, sizeof(label), "%s  [EQUIP]", gd.name);
        else std::snprintf(label, sizeof(label), "%s  - BUY %d GOLD", gd.name, gd.cost);
        if (m_ui->Button(label)) {
            if (unlocked) {
                m_selectedGadget = selected ? -1 : i;
                RequestConfigSave();
            } else if (m_metaGold >= gd.cost) {
                m_metaGold -= gd.cost;
                m_unlockedGadgets |= (1u << static_cast<unsigned>(i));
                m_selectedGadget = i;
                RequestConfigSave();
                SaveConfig();
            }
        }
        m_ui->LabelDim(gd.desc);
    }
    m_ui->Spacing(6.0f);
    m_ui->Separator();
    if (m_ui->Button(txt::kBack) || m_navCancel) {
        m_screen = Screen::Menu;
    }
    m_ui->EndFrame();

    DrawTextAt(renderer, txt::kArmoryHint, m_width * 0.5f - 110.0f, (float)m_height - 52.0f, 14, col::kHudDim);
}

void StealthGame::RenderPause(Renderer& renderer) {
    RenderWorld(renderer);
    RenderHUD(renderer);
    RenderMinimap(renderer);
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, col::kOverlay);

    EnsureUi(renderer);
    m_ui->BeginFrame(MakeNavState());
    m_ui->BeginModal(480.0f, 360.0f);
    m_ui->Label(txt::kPaused, ui::Align::Center);
    char stats[96];
    std::snprintf(stats, sizeof(stats), txt::kPauseStats, m_gold, m_floor, m_hp);
    m_ui->LabelDim(stats, ui::Align::Center);
    char objBuf[160];
    const char* keyTxt = !m_needKey ? "" : (m_hasKey ? " | KEY OK" : " | KEY LOCKED");
    std::snprintf(objBuf, sizeof(objBuf), "OBJ: %s%s", ObjectiveTitle(), keyTxt);
    m_ui->LabelDim(objBuf, ui::Align::Center);
    char mutBuf[192];
    mutBuf[0] = '\0';
    for (int i = 0; i < static_cast<int>(Mutator::Count); ++i) {
        if (!HasMutator(static_cast<Mutator>(i))) continue;
        if (mutBuf[0] != '\0') std::snprintf(mutBuf + std::strlen(mutBuf), sizeof(mutBuf) - std::strlen(mutBuf), ", ");
        std::snprintf(mutBuf + std::strlen(mutBuf), sizeof(mutBuf) - std::strlen(mutBuf), "%s", kMutatorDefs[i].name);
    }
    if (mutBuf[0] != '\0') {
        char mline[224];
        std::snprintf(mline, sizeof(mline), "MUTATORS: %s", mutBuf);
        m_ui->LabelDim(mline, ui::Align::Center);
    }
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
    renderer.DrawRect(0, 0, (float)m_width, (float)m_height, Color{ 0,0,0,0.62f });
    DrawGlowText(renderer, title, m_width * 0.5f, m_height * 0.17f, titleSize, titleColor);
    float sw = FontForHeight(18).Measure(status);
    DrawTextAt(renderer, status, m_width * 0.5f - sw * 0.5f, m_height * 0.255f, 18, col::kHudDim);

    char scoreBuf[64]; std::snprintf(scoreBuf, sizeof(scoreBuf), txt::kScoreLine, m_gold);
    char bestBuf[64];  std::snprintf(bestBuf, sizeof(bestBuf), txt::kBestLine, m_highScore);
    char bankBuf[128]; std::snprintf(bankBuf, sizeof(bankBuf), "BANKED +%d META GOLD  (TOTAL %d)", m_lastBanked, m_metaGold);
    float w1 = FontForHeight(24).Measure(scoreBuf);
    float w2 = FontForHeight(18).Measure(bestBuf);
    float w3 = FontForHeight(16).Measure(bankBuf);
    DrawTextAt(renderer, scoreBuf, m_width * 0.5f - w1 * 0.5f, m_height * 0.305f, 24, scoreColor);
    DrawTextAt(renderer, bestBuf, m_width * 0.5f - w2 * 0.5f, m_height * 0.350f, 18, col::kHudDim);
    DrawTextAt(renderer, bankBuf, m_width * 0.5f - w3 * 0.5f, m_height * 0.390f, 16, col::kGold);

    if (m_endScreenTimer <= 0.0f) {
        EnsureUi(renderer);
        m_ui->BeginFrame(MakeNavState());
        m_ui->BeginModal(420.0f, 140.0f);
        if (m_ui->Button(txt::kPlayAgain, ui::Align::Center)) { NewRun(); m_screen = Screen::Playing; }
        if (m_ui->Button(txt::kQuitToMenu, ui::Align::Center)) { m_screen = Screen::Menu; }
        m_ui->EndModal();
        m_ui->EndFrame();
    }
}

void StealthGame::RenderGameOver(Renderer& renderer) {
    char status[128];
    std::snprintf(status, sizeof(status), "THE GUARDS GOT YOU ON FLOOR %d (%s)", m_floor, game::BiomeDefs(m_biome).name);
    RenderEndScreen(renderer, txt::kGameOver, 7.5f, col::kGuardAlert, status, col::kHudText);
}

void StealthGame::RenderVictory(Renderer& renderer) {
    RenderEndScreen(renderer, txt::kVictory, 6.5f, col::kExit, txt::kWinStatus, col::kGold);
}



