#include "stealth_game.h"
#include <algorithm>
#include <cmath>

using namespace lightfeather;
namespace cfg = game::ConfigKey;
namespace lim = game::ConfigLimit;

namespace game {
namespace {
struct SpecialKeyLabel { uint32_t code; const char* label; };
constexpr SpecialKeyLabel kSpecialKeys[] = {
    { VK_LEFT, "LEFT" }, { VK_RIGHT, "RIGHT" }, { VK_UP, "UP" }, { VK_DOWN, "DOWN" },
    { VK_SPACE, "SPACE" }, { VK_RETURN, "ENTER" }, { VK_ESCAPE, "ESC" },
    { VK_SHIFT, "SHIFT" }, { VK_CONTROL, "CTRL" }, { VK_TAB, "TAB" }
};

const char* VkLabel(uint32_t vk) {
    for (const auto& e : kSpecialKeys) if (e.code == vk) return e.label;
    static char letter[2] = { 0, 0 };
    if (vk >= 'A' && vk <= 'Z') { letter[0] = static_cast<char>(vk); return letter; }
    if (vk >= '0' && vk <= '9') { letter[0] = static_cast<char>(vk); return letter; }
    return "KEY";
}

DataStore MakeDefaultStore() {
    const auto& d = kDefaultSettings;
    DataStore store;
    store.Set(cfg::kDifficulty, static_cast<int32_t>(d.difficulty));
    store.Set(cfg::kShowMinimap, d.showMinimap);
    store.Set(cfg::kShowFov, d.showFov);
    store.Set(cfg::kVSync, d.vsync);
    store.Set(cfg::kLowLatency, d.lowLatency);
    store.Set(cfg::kMusicEnabled, d.musicEnabled);
    store.Set(cfg::kMusicVolume, d.musicVolume);
    store.Set(cfg::kVibrationLevel, static_cast<int32_t>(d.vibrationLevel));
    store.Set(cfg::kHighScore, static_cast<int32_t>(0));
    store.Set(cfg::kBestFloor, static_cast<int32_t>(0));
    store.Set(cfg::kMetaGold, static_cast<int32_t>(0));
    store.Set(cfg::kMetaUnlocked, static_cast<int32_t>(0));
    store.Set(cfg::kMetaSelected, static_cast<int32_t>(-1));
    store.Set(cfg::kMetaRuns, static_cast<int32_t>(0));
    store.Set(cfg::kMetaGame, "shadow-heist");
    store.Set(cfg::kMetaVersion, lim::kConfigVersion);
    return store;
}
} // namespace

void SetupBindings(Input& input) {
    input.ClearContexts();

    auto& menu = input.AddContext("menu");
    menu.Bind(Aid(GameAction::MoveUp),    VK_UP);
    menu.Bind(Aid(GameAction::MoveUp),    'W');
    menu.Bind(Aid(GameAction::MoveUp),    GamepadButton::DPadUp);
    menu.BindAxis(Aid(GameAction::MoveUp), GamepadAxis::LeftY, Bindings::kMenuStickThreshold, -1.0f);
    menu.Bind(Aid(GameAction::MoveDown),  VK_DOWN);
    menu.Bind(Aid(GameAction::MoveDown),  'S');
    menu.Bind(Aid(GameAction::MoveDown),  GamepadButton::DPadDown);
    menu.BindAxis(Aid(GameAction::MoveDown), GamepadAxis::LeftY, Bindings::kMenuStickThreshold, 1.0f);
    menu.Bind(Aid(GameAction::MoveLeft),  VK_LEFT);
    menu.Bind(Aid(GameAction::MoveLeft),  'A');
    menu.Bind(Aid(GameAction::MoveLeft),  GamepadButton::DPadLeft);
    menu.BindAxis(Aid(GameAction::MoveLeft), GamepadAxis::LeftX, Bindings::kMenuStickThreshold, -1.0f);
    menu.Bind(Aid(GameAction::MoveRight), VK_RIGHT);
    menu.Bind(Aid(GameAction::MoveRight), 'D');
    menu.Bind(Aid(GameAction::MoveRight), GamepadButton::DPadRight);
    menu.BindAxis(Aid(GameAction::MoveRight), GamepadAxis::LeftX, Bindings::kMenuStickThreshold, 1.0f);
    menu.Bind(Aid(GameAction::Confirm),   VK_RETURN);
    menu.Bind(Aid(GameAction::Confirm),   VK_SPACE);
    menu.Bind(Aid(GameAction::Confirm),   GamepadButton::A);
    menu.Bind(Aid(GameAction::Cancel),    VK_ESCAPE);
    menu.Bind(Aid(GameAction::Cancel),    GamepadButton::B);
    menu.Bind(Aid(GameAction::Cancel),    GamepadButton::Start);

    auto& play = input.AddContext("gameplay");
    play.Bind(Aid(GameAction::MoveUp),    VK_UP);
    play.Bind(Aid(GameAction::MoveUp),    'W');
    play.Bind(Aid(GameAction::MoveUp),    GamepadButton::DPadUp);
    play.BindAxis(Aid(GameAction::MoveUp), GamepadAxis::LeftY, Bindings::kMenuStickThreshold, -1.0f);
    play.Bind(Aid(GameAction::MoveDown),  VK_DOWN);
    play.Bind(Aid(GameAction::MoveDown),  'S');
    play.Bind(Aid(GameAction::MoveDown),  GamepadButton::DPadDown);
    play.BindAxis(Aid(GameAction::MoveDown), GamepadAxis::LeftY, Bindings::kMenuStickThreshold, 1.0f);
    play.Bind(Aid(GameAction::MoveLeft),  VK_LEFT);
    play.Bind(Aid(GameAction::MoveLeft),  'A');
    play.Bind(Aid(GameAction::MoveLeft),  GamepadButton::DPadLeft);
    play.BindAxis(Aid(GameAction::MoveLeft), GamepadAxis::LeftX, Bindings::kMenuStickThreshold, -1.0f);
    play.Bind(Aid(GameAction::MoveRight), VK_RIGHT);
    play.Bind(Aid(GameAction::MoveRight), 'D');
    play.Bind(Aid(GameAction::MoveRight), GamepadButton::DPadRight);
    play.BindAxis(Aid(GameAction::MoveRight), GamepadAxis::LeftX, Bindings::kMenuStickThreshold, 1.0f);
    play.Bind(Aid(GameAction::Sneak),     VK_SHIFT);
    play.Bind(Aid(GameAction::Sneak),     GamepadButton::X);
    play.Bind(Aid(GameAction::Sneak),     GamepadButton::LeftShoulder);
    play.Bind(Aid(GameAction::Interact),  'E');
    play.Bind(Aid(GameAction::Interact),  VK_RETURN);
    play.Bind(Aid(GameAction::Interact),  GamepadButton::A);
    play.Bind(Aid(GameAction::Throw),     'Q');
    play.Bind(Aid(GameAction::Throw),     MouseButton::Right);
    play.Bind(Aid(GameAction::Throw),     GamepadButton::Y);
    play.Bind(Aid(GameAction::Disguise),  'R');
    play.Bind(Aid(GameAction::Disguise),  GamepadButton::RightShoulder);
    play.Bind(Aid(GameAction::Cancel),    VK_ESCAPE);
    play.Bind(Aid(GameAction::Cancel),    GamepadButton::B);
    play.Bind(Aid(GameAction::Cancel),    GamepadButton::Start);

    input.PushContext("menu");
}

const char* BindingLabel(const Input::Binding& b) {
    using B = Input::Binding;
    switch (b.source) {
    case B::Source::Key: return VkLabel(b.code);
    case B::Source::Mouse:
        switch (static_cast<MouseButton>(b.code)) {
        case MouseButton::Left: return "LMB";
        case MouseButton::Right: return "RMB";
        case MouseButton::Middle: return "MMB";
        default: return "MOUSE";
        }
    case B::Source::Gamepad:
        switch (static_cast<GamepadButton>(b.code)) {
        case GamepadButton::A: return "GP A";
        case GamepadButton::B: return "GP B";
        case GamepadButton::X: return "GP X";
        case GamepadButton::Y: return "GP Y";
        case GamepadButton::DPadUp: return "GP UP";
        case GamepadButton::DPadDown: return "GP DOWN";
        case GamepadButton::DPadLeft: return "GP LEFT";
        case GamepadButton::DPadRight: return "GP RIGHT";
        case GamepadButton::Start: return "START";
        case GamepadButton::Back: return "BACK";
        case GamepadButton::LeftShoulder: return "LB";
        case GamepadButton::RightShoulder: return "RB";
        default: return "GP BTN";
        }
    case B::Source::Axis:
        switch (static_cast<GamepadAxis>(b.code)) {
        case GamepadAxis::LeftX: return "STICK X";
        case GamepadAxis::LeftY: return "STICK Y";
        case GamepadAxis::RightX: return "R STICK X";
        case GamepadAxis::RightY: return "R STICK Y";
        case GamepadAxis::LeftTrigger: return "LT";
        case GamepadAxis::RightTrigger: return "RT";
        default: return "AXIS";
        }
    }
    return Text::kNoBinding;
}
} // namespace game

void StealthGame::LoadConfig() {
    const DataStore defaults = game::MakeDefaultStore();
    m_config = defaults;
    if (!m_config.LoadText(game::Files::kConfigText)) {
        m_config = defaults;
        if (!m_config.LoadBinary(game::Files::kConfigBinary)) {
            m_config = defaults;
            m_config.LoadJson(game::Files::kConfigJson);
        }
    }
    ApplyConfigValues();
}

void StealthGame::ApplyConfigValues() {
    const auto& d = game::kDefaultSettings;
    int diff = static_cast<int>(m_config.GetInt32(cfg::kDifficulty, static_cast<int32_t>(d.difficulty)));
    if (diff < 0 || diff > 2) diff = 1;
    m_difficulty = static_cast<Difficulty>(diff);
    m_showMinimap = m_config.GetBool(cfg::kShowMinimap, d.showMinimap);
    m_showFov = m_config.GetBool(cfg::kShowFov, d.showFov);
    m_vsync = m_config.GetBool(cfg::kVSync, d.vsync);
    m_lowLatency = m_config.GetBool(cfg::kLowLatency, d.lowLatency);
    m_musicEnabled = m_config.GetBool(cfg::kMusicEnabled, d.musicEnabled);
    m_musicVolume = Clamp(m_config.GetFloat(cfg::kMusicVolume, d.musicVolume), lim::kVolumeMin, lim::kVolumeMax);
    m_vibrationLevel = static_cast<int>(m_config.GetInt32(cfg::kVibrationLevel,
        m_config.GetBool(cfg::kVibrationLegacy, d.vibrationLevel > 0) ? d.vibrationLevel : 0));
    m_vibrationLevel = Clamp(m_vibrationLevel, 0, game::kVibrationLevelCount - 1);
    m_highScore = (std::max)(0, static_cast<int>(m_config.GetInt32(cfg::kHighScore, 0)));
    m_bestFloor = (std::max)(0, static_cast<int>(m_config.GetInt32(cfg::kBestFloor, 0)));
    m_metaGold = (std::max)(0, static_cast<int>(m_config.GetInt32(cfg::kMetaGold, 0)));
    const uint32_t gadgetMask = (1u << static_cast<unsigned>(Gadget::Count)) - 1u;
    m_unlockedGadgets = static_cast<uint32_t>(m_config.GetInt32(cfg::kMetaUnlocked, 0)) & gadgetMask;
    int sel = static_cast<int>(m_config.GetInt32(cfg::kMetaSelected, -1));
    if (sel < 0 || sel >= static_cast<int>(Gadget::Count) ||
        (m_unlockedGadgets & (1u << static_cast<unsigned>(sel))) == 0) {
        sel = -1;
    }
    m_selectedGadget = sel;
    m_runs = (std::max)(0, static_cast<int>(m_config.GetInt32(cfg::kMetaRuns, 0)));
}

void StealthGame::RequestConfigSave() {
    m_configSavePending = true;
    m_configSaveTimer = game::Timing::kConfigSaveDebounceSeconds;
}

void StealthGame::SaveConfig() {
    m_config.Set(cfg::kDifficulty, static_cast<int32_t>(m_difficulty));
    m_config.Set(cfg::kShowMinimap, m_showMinimap);
    m_config.Set(cfg::kShowFov, m_showFov);
    m_config.Set(cfg::kVSync, m_vsync);
    m_config.Set(cfg::kLowLatency, m_lowLatency);
    m_config.Set(cfg::kMusicEnabled, m_musicEnabled);
    m_config.Set(cfg::kMusicVolume, m_musicVolume);
    m_config.Set(cfg::kVibrationLevel, static_cast<int32_t>(m_vibrationLevel));
    m_config.Set(cfg::kHighScore, static_cast<int32_t>(m_highScore));
    m_config.Set(cfg::kBestFloor, static_cast<int32_t>(m_bestFloor));
    m_config.Set(cfg::kMetaGold, static_cast<int32_t>(m_metaGold));
    m_config.Set(cfg::kMetaUnlocked, static_cast<int32_t>(m_unlockedGadgets));
    m_config.Set(cfg::kMetaSelected, static_cast<int32_t>(m_selectedGadget));
    m_config.Set(cfg::kMetaRuns, static_cast<int32_t>(m_runs));
    m_config.Set(cfg::kMetaGame, "shadow-heist");
    m_config.Set(cfg::kMetaVersion, lim::kConfigVersion);
    m_config.SaveText(game::Files::kConfigText);
    m_config.SaveBinary(game::Files::kConfigBinary);
    m_config.SaveJson(game::Files::kConfigJson);
    m_configSavePending = false;
}

void StealthGame::ApplyInputSettings(Input& input) {
    InputSettings s = input.GetSettings();
    s.gamepadSensitivity = 1.0f;
    input.SetSettings(s);
}

static bool FileExistsW(const wchar_t* p) {
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

void StealthGame::ApplyAudioSettings() {
    m_audio.SetEnabled(m_musicEnabled);
    m_audio.SetMasterVolume(m_musicVolume);
    {
        const wchar_t* tickCandidates[] = {
            L"assets\\tick.wav", L"..\\assets\\tick.wav", L"..\\..\\assets\\tick.wav"
        };
        std::wstring tickPath;
        for (const wchar_t* p : tickCandidates) { if (FileExistsW(p)) { tickPath = p; break; } }
        m_audio.SetTickPath(tickPath);
    }
    if (!m_audio.IsOpen()) {
        const wchar_t* stealthCandidates[] = {
            L"assets\\stealth.mp3", L"..\\assets\\stealth.mp3", L"..\\..\\assets\\stealth.mp3",
            L"assets\\stealth.wav", L"..\\assets\\stealth.wav", L"..\\..\\assets\\stealth.wav",
            L"assets\\music.mp3",   L"..\\assets\\music.mp3"
        };
        const wchar_t* alertCandidates[] = {
            L"assets\\alert.mp3", L"..\\assets\\alert.mp3", L"..\\..\\assets\\alert.mp3",
            L"assets\\alert.wav", L"..\\assets\\alert.wav", L"..\\..\\assets\\alert.wav"
        };
        std::wstring stealthPath;
        std::wstring alertPath;
        for (const wchar_t* p : stealthCandidates) { if (FileExistsW(p)) { stealthPath = p; break; } }
        for (const wchar_t* p : alertCandidates) { if (FileExistsW(p)) { alertPath = p; break; } }
        if (!stealthPath.empty()) {
            if (alertPath.empty()) alertPath = stealthPath;
            m_audio.Open(stealthPath, alertPath);
        }
    }
}

void StealthGame::ResetSettings(Input& input) {
    const auto& d = game::kDefaultSettings;
    m_difficulty = d.difficulty;
    m_showMinimap = d.showMinimap;
    m_showFov = d.showFov;
    m_vsync = d.vsync;
    m_lowLatency = d.lowLatency;
    m_musicEnabled = d.musicEnabled;
    m_musicVolume = d.musicVolume;
    m_vibrationLevel = d.vibrationLevel;
    if (m_engine) {
        m_engine->SetVSync(m_vsync);
        m_engine->SetLowLatency(m_lowLatency);
    }
    ApplyInputSettings(input);
    ApplyAudioSettings();
    RequestConfigSave();
}

void StealthGame::SyncInputContext(Input& input) {
    const bool gameplay = (m_screen == Screen::Playing);
    if (gameplay != m_gameplayContext) {
        input.PopContext();
        input.PushContext(gameplay ? "gameplay" : "menu");
        m_gameplayContext = gameplay;
    }
}

void StealthGame::StopVibration(Input& input) {
    input.StopVibration(0);
    m_vibrationActive = false;
    m_vibrationTimer = 0.0f;
}

void StealthGame::PulseVibration(Input& input, float left, float right, float seconds) {
    if (m_vibrationLevel <= 0) return;
    const auto& v = game::kVibrationLevels[m_vibrationLevel];
    input.SetVibration(0, left * v.leftMotor * 2.0f, right * v.rightMotor * 2.0f);
    m_vibrationActive = true;
    m_vibrationTimer = seconds;
}

void StealthGame::EnsureUi(Renderer& renderer) {
    if (m_canvas && m_ui) return;
    m_canvas = std::make_unique<ui::RendererCanvas>(renderer);
    ui::Theme theme;
    theme.accent = game::Colors::kUiAccent;
    theme.focus = game::Colors::kUiFocus;
    theme.panel = game::Colors::kUiPanel;
    theme.panelBorder = game::Colors::kUiPanelBorder;
    theme.text = game::Colors::kUiText;
    theme.textDim = game::Colors::kUiTextDim;
    theme.itemFill = game::Colors::kUiItemFill;
    theme.itemBorder = game::Colors::kUiItemBorder;
    theme.glow = game::Colors::kUiGlow;
    theme.shadow = game::Colors::kUiShadow;
    theme.itemHeight = 32.0f;
    theme.spacing = 6.0f;
    theme.padding = 14.0f;
    theme.fontHeight = 18;
    m_ui = std::make_unique<ui::Ui>(m_engine->GetInput(), *m_canvas, theme);
}










