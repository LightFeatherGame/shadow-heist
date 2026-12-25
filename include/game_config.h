#pragma once
#include "lightfeather_engine.h"
#include "lightfeather_math.h"
#include <cstdint>
#include <cstddef>

// ------------------------------------------------------------
// Shadow Heist - single source of truth for game data.
// A top-down stealth roguelike built on LightFeather Engine.
// ------------------------------------------------------------

enum class Screen {
    Splash,
    Menu,
    Settings,
    Controls,
    Playing,
    Paused,
    GameOver,
    Victory
};

enum class Difficulty {
    Easy = 0,
    Normal = 1,
    Hard = 2
};

enum class GameAction : lightfeather::Input::ActionId {
    MoveLeft = 1,
    MoveRight,
    MoveUp,
    MoveDown,
    Sneak,
    Interact,
    Confirm,
    Cancel
};

enum class Tile : uint8_t {
    Wall = 0,
    Floor = 1,
    Shadow = 2,
    Door = 3,
    Exit = 4,
};

enum class GuardState : uint8_t {
    Patrol = 0,
    Suspicious = 1,
    Alert = 2,
};

namespace game {

constexpr const char* kGameVersion = "1.0.0";

constexpr auto Aid(GameAction action) -> lightfeather::Input::ActionId {
    return static_cast<lightfeather::Input::ActionId>(action);
}

// --- Files ----------------------------------------------------
namespace Files {
    constexpr const char* kConfigText   = "shadow_heist.cfg";
    constexpr const char* kConfigBinary = "shadow_heist.dat";
    constexpr const char* kConfigJson   = "shadow_heist.json";
    constexpr const char* kBindings     = "shadow_heist_input.cfg";
}

// --- Persistence keys -----------------------------------------
namespace ConfigKey {
    constexpr const char* kDifficulty         = "settings.difficulty";
    constexpr const char* kMasterVolume       = "settings.masterVolume"; // reserved, 0-1
    constexpr const char* kMusicEnabled       = "settings.musicEnabled";
    constexpr const char* kMusicVolume        = "settings.musicVolume";
    constexpr const char* kShowMinimap        = "settings.showMinimap";
    constexpr const char* kShowFov            = "settings.showFov";
    constexpr const char* kVSync              = "settings.vsync";
    constexpr const char* kLowLatency         = "settings.lowLatency";
    constexpr const char* kVibrationLevel     = "settings.vibrationLevel";
    constexpr const char* kVibrationLegacy    = "settings.vibration";
    constexpr const char* kHighScore          = "profile.highScore";
    constexpr const char* kBestFloor          = "profile.bestFloor";
    constexpr const char* kMetaGame           = "meta.game";
    constexpr const char* kMetaVersion        = "meta.configVersion";
}

namespace ConfigLimit {
    constexpr int32_t kConfigVersion     = 1;
    constexpr float kVolumeMin           = 0.0f;
    constexpr float kVolumeMax           = 1.0f;
}

struct SettingsDefaults {
    Difficulty difficulty     = Difficulty::Normal;
    bool showMinimap          = true;
    bool showFov              = true;
    bool vsync                = true;
    bool lowLatency           = true;
    bool musicEnabled         = true;
    float musicVolume         = 0.70f;
    int vibrationLevel        = 2; // 0..3
};
constexpr SettingsDefaults kDefaultSettings{};

struct RumbleStrength { float leftMotor; float rightMotor; };
constexpr RumbleStrength kVibrationLevels[] = {
    { 0.00f, 0.00f }, { 0.25f, 0.15f }, { 0.45f, 0.25f }, { 0.70f, 0.40f }
};
constexpr int kVibrationLevelCount = 4;

// --- Difficulty / balance -------------------------------------
struct DifficultyPreset {
    int guardCountBase;      // guards on floor 1
    int guardCountPerFloor;  // extra guards per floor
    float guardSpeed;        // tiles per second
    float alertSpeedMul;     // speed multiplier when alert
    float viewDistance;      // tiles
    float viewAngleDeg;      // half-angle degrees (cone each side of facing)
    float suspicionTime;     // seconds seen before alert
    float loseSightTime;     // seconds to calm down
    int playerHp;
    int lootCount;
    int medkitCount;
};
constexpr DifficultyPreset kDifficultyPresets[] = {
    // Easy
    { 2, 1, 2.2f, 1.35f, 5.5f, 40.0f, 0.75f, 2.5f, 5, 6, 2 },
    // Normal
    { 3, 1, 2.6f, 1.45f, 6.2f, 45.0f, 0.55f, 2.0f, 4, 5, 1 },
    // Hard
    { 4, 1, 3.0f, 1.55f, 7.0f, 50.0f, 0.40f, 1.6f, 3, 5, 1 },
};

inline const DifficultyPreset& Preset(Difficulty d) {
    int i = static_cast<int>(d);
    if (i < 0 || i > 2) i = 1;
    return kDifficultyPresets[i];
}

constexpr const char* kDifficultyLabels[] = { "EASY", "NORMAL", "HARD" };
constexpr const char* kVibrationLabels[]  = { "OFF", "LOW", "MED", "HIGH" };
constexpr const char* kSettingsTabs[]     = { "GAME", "VIDEO" };

// --- Map / rules ----------------------------------------------
namespace Rules {
    constexpr int kMapW = 41; // odd for maze/room carving
    constexpr int kMapH = 31;
    constexpr int kMaxFloors = 8;

    constexpr float kTileSize = 24.0f; // pixels at 1:1
    constexpr float kPlayerSpeed = 4.6f;  // tiles/sec
    constexpr float kSneakMul = 0.45f;
    constexpr float kPlayerRadius = 0.30f; // tile units

    constexpr int   kMinRooms = 6;
    constexpr int   kMaxRooms = 10;
    constexpr int   kRoomMinSize = 4;
    constexpr int   kRoomMaxSize = 8;

    constexpr float kGuardRadius = 0.30f;
    constexpr float kCatchDistance = 0.55f;
    constexpr float kCatchCooldown = 1.2f;  // seconds of invuln after being caught
    constexpr int   kCatchDamage = 1;
    constexpr float kAlertDecayRate = 0.15f; // suspicion decay per sec when not seen
    constexpr float kSuspicionBuildMul = 1.0f; // multiplied by visibility
    constexpr float kShadowVisibility = 0.25f; // how visible in shadow
    constexpr float kLightVisibility = 1.0f;
    constexpr float kSneakVisibilityMul = 0.65f;

    constexpr int   kGoldValue = 25;
    constexpr int   kBigGoldValue = 75;
    constexpr int   kExitBonusPerFloor = 50;
    constexpr int   kAllClearBonus = 500;
    constexpr int   kHealAmount = 1;

    constexpr float kPickupRadius = 0.45f;
    constexpr float kExitRadius = 0.55f;

    constexpr float kTurnLerp = 14.0f; // radians/sec smoothing for facing
}

// --- Timings --------------------------------------------------
namespace Timing {
    constexpr float kMaxDeltaSeconds = 0.05f;
    constexpr float kConfigPollSeconds = 3.0f;
    constexpr float kConfigSaveDebounceSeconds = 0.25f;
    constexpr float kSplashSeconds = 3.0f;
    constexpr float kEndScreenLockoutSeconds = 0.45f;
    constexpr float kVibrationPulseSeconds = 0.18f;
    constexpr float kFloorIntroSeconds = 1.6f;
}

// --- Input ----------------------------------------------------
namespace Bindings {
    constexpr float kMenuStickThreshold = 0.55f;
    struct ControlRow { GameAction action; const char* label; };
    constexpr ControlRow kControlRows[] = {
        { GameAction::MoveUp,    "MOVE UP"    },
        { GameAction::MoveDown,  "MOVE DOWN"  },
        { GameAction::MoveLeft,  "MOVE LEFT"  },
        { GameAction::MoveRight, "MOVE RIGHT" },
        { GameAction::Sneak,     "SNEAK"      },
        { GameAction::Interact,  "INTERACT"   },
        { GameAction::Cancel,    "CANCEL"     },
    };
    constexpr int kControlRowCount = 7;
}

// --- Layout / palette -----------------------------------------
namespace Layout {
    constexpr int kFontMinHeight = 10;
    constexpr int kFontMaxHeight = 96;
    constexpr float kBlockToPixelRatio = 5.25f;
    constexpr float kGlowAlpha = 0.24f;
    constexpr float kGlowOffset = 2.0f;
    constexpr float kHudHeight = 44.0f;
    constexpr float kHudPadX = 18.0f;
}

namespace Colors {
    constexpr lightfeather::Color kBg          { 0.05f, 0.06f, 0.08f, 1.00f };
    constexpr lightfeather::Color kWall        { 0.18f, 0.20f, 0.26f, 1.00f };
    constexpr lightfeather::Color kWallTop     { 0.26f, 0.29f, 0.36f, 1.00f };
    constexpr lightfeather::Color kFloor       { 0.13f, 0.14f, 0.17f, 1.00f };
    constexpr lightfeather::Color kFloorAlt    { 0.15f, 0.16f, 0.19f, 1.00f };
    constexpr lightfeather::Color kShadowFloor { 0.07f, 0.08f, 0.11f, 1.00f };
    constexpr lightfeather::Color kShadowAlt   { 0.08f, 0.09f, 0.12f, 1.00f };
    constexpr lightfeather::Color kDoor        { 0.42f, 0.30f, 0.18f, 1.00f };
    constexpr lightfeather::Color kExit        { 0.20f, 0.85f, 0.55f, 1.00f };
    constexpr lightfeather::Color kExitGlow    { 0.20f, 0.85f, 0.55f, 0.25f };
    constexpr lightfeather::Color kGold        { 1.00f, 0.82f, 0.25f, 1.00f };
    constexpr lightfeather::Color kGoldDim     { 0.75f, 0.58f, 0.18f, 1.00f };
    constexpr lightfeather::Color kMedkit      { 0.30f, 0.90f, 0.45f, 1.00f };
    constexpr lightfeather::Color kPlayer      { 0.35f, 0.75f, 1.00f, 1.00f };
    constexpr lightfeather::Color kPlayerSneak { 0.20f, 0.45f, 0.70f, 1.00f };
    constexpr lightfeather::Color kPlayerGlow  { 0.35f, 0.75f, 1.00f, 0.18f };
    constexpr lightfeather::Color kGuard       { 0.95f, 0.45f, 0.25f, 1.00f };
    constexpr lightfeather::Color kGuardSus    { 1.00f, 0.75f, 0.20f, 1.00f };
    constexpr lightfeather::Color kGuardAlert  { 1.00f, 0.25f, 0.25f, 1.00f };
    constexpr lightfeather::Color kVision      { 1.00f, 0.90f, 0.45f, 0.10f };
    constexpr lightfeather::Color kVisionAlert { 1.00f, 0.25f, 0.20f, 0.13f };
    constexpr lightfeather::Color kVisionSus   { 1.00f, 0.75f, 0.20f, 0.11f };
    constexpr lightfeather::Color kFogHidden   { 0.00f, 0.00f, 0.00f, 0.82f };
    constexpr lightfeather::Color kFogSeen     { 0.00f, 0.00f, 0.00f, 0.45f };

    constexpr lightfeather::Color kHudBar      { 0.02f, 0.03f, 0.05f, 0.78f };
    constexpr lightfeather::Color kHudText     { 0.92f, 0.95f, 0.98f, 1.00f };
    constexpr lightfeather::Color kHudDim      { 0.62f, 0.70f, 0.78f, 1.00f };
    constexpr lightfeather::Color kHudAccent   { 0.45f, 0.90f, 1.00f, 1.00f };
    constexpr lightfeather::Color kHudWarn     { 1.00f, 0.45f, 0.35f, 1.00f };
    constexpr lightfeather::Color kHpFull      { 0.35f, 0.90f, 0.50f, 1.00f };
    constexpr lightfeather::Color kHpEmpty     { 0.25f, 0.18f, 0.18f, 1.00f };

    constexpr lightfeather::Color kTitle       { 0.55f, 0.90f, 1.00f, 1.00f };
    constexpr lightfeather::Color kTitleDim    { 0.80f, 0.88f, 0.95f, 1.00f };
    constexpr lightfeather::Color kOverlay     { 0.00f, 0.00f, 0.00f, 0.55f };

    // UI theme
    constexpr lightfeather::Color kUiAccent     { 0.30f, 0.75f, 0.95f, 1.00f };
    constexpr lightfeather::Color kUiFocus      { 0.55f, 0.95f, 1.00f, 1.00f };
    constexpr lightfeather::Color kUiPanel      { 0.04f, 0.06f, 0.09f, 0.92f };
    constexpr lightfeather::Color kUiPanelBorder{ 0.22f, 0.42f, 0.58f, 1.00f };
    constexpr lightfeather::Color kUiText       { 0.92f, 0.96f, 1.00f, 1.00f };
    constexpr lightfeather::Color kUiTextDim    { 0.58f, 0.68f, 0.78f, 1.00f };
    constexpr lightfeather::Color kUiItemFill   { 0.07f, 0.10f, 0.14f, 0.90f };
    constexpr lightfeather::Color kUiItemBorder { 0.22f, 0.30f, 0.40f, 0.90f };
    constexpr lightfeather::Color kUiGlow       { 0.30f, 0.75f, 0.95f, 0.22f };
    constexpr lightfeather::Color kUiShadow     { 0.00f, 0.00f, 0.00f, 0.55f };
}

// --- Text -----------------------------------------------------
namespace Text {
    constexpr const char* kGameTitle      = "SHADOW HEIST";
    constexpr const char* kTagline        = "A STEALTH ROGUELIKE";
    constexpr const char* kEngineCredit   = "BUILT ON LIGHTFEATHER ENGINE";
    constexpr const char* kPressEnter     = "PRESS ENTER";
    constexpr const char* kMainMenu       = "MAIN MENU";
    constexpr const char* kSettings       = "SETTINGS";
    constexpr const char* kSettingsSub    = "TUNE THE HEIST";
    constexpr const char* kControls       = "CONTROLS";
    constexpr const char* kPaused         = "PAUSED";
    constexpr const char* kGameOver       = "CAUGHT";
    constexpr const char* kVictory        = "HEIST COMPLETE";

    constexpr const char* kStartRun       = "START HEIST";
    constexpr const char* kExit           = "EXIT";
    constexpr const char* kResetDefaults  = "RESET DEFAULTS";
    constexpr const char* kBack           = "BACK";
    constexpr const char* kResetKeys      = "RESET KEYS";
    constexpr const char* kRetry          = "TRY AGAIN";
    constexpr const char* kPlayAgain      = "NEW HEIST";
    constexpr const char* kResume         = "RESUME";
    constexpr const char* kRestart        = "RESTART";
    constexpr const char* kQuitToMenu     = "QUIT TO MENU";

    constexpr const char* kMenuHint       = "ARROWS / WASD NAVIGATE   ENTER SELECT";
    constexpr const char* kSettingsHint   = "ARROWS / WASD NAVIGATE   ENTER CHANGE   ESC BACK";
    constexpr const char* kControlsHint   = "ENTER TO REBIND   ESC BACK";
    constexpr const char* kRebindPrompt1  = "PRESS A KEY, MOUSE BUTTON OR PAD";
    constexpr const char* kRebindPrompt2  = "ESC TO CANCEL";
    constexpr const char* kNoBinding      = "NONE";

    constexpr const char* kFloorLabel     = "FLOOR";
    constexpr const char* kGoldLabel      = "GOLD";
    constexpr const char* kHpLabel        = "HP";
    constexpr const char* kSeenLabel      = "SEEN";
    constexpr const char* kHiddenLabel    = "HIDDEN";
    constexpr const char* kAlertLabel     = "ALERT";
    constexpr const char* kFloorIntro     = "FLOOR %d / %d";
    constexpr const char* kSneakHint      = "SHIFT SNEAK   E / ENTER INTERACT   ESC PAUSE";
    constexpr const char* kScoreLine      = "GOLD %d";
    constexpr const char* kBestLine       = "BEST %d";
    constexpr const char* kFloorLine      = "FLOOR %d / %d";
    constexpr const char* kPauseStats     = "GOLD %d   FLOOR %d   HP %d";
    constexpr const char* kCaughtStatus   = "THE GUARDS GOT YOU ON FLOOR %d";
    constexpr const char* kWinStatus      = "YOU ESCAPED WITH THE LOOT";

    // settings labels
    constexpr const char* kDifficultyLabel = "DIFFICULTY";
    constexpr const char* kMinimapLabel    = "MINIMAP";
    constexpr const char* kFovLabel        = "SHOW VISION";
    constexpr const char* kMusicLabel      = "MUSIC";
    constexpr const char* kMusicVolLabel   = "MUSIC VOLUME";
    constexpr const char* kVSyncLabel      = "VSYNC";
    constexpr const char* kLowLatencyLabel = "LOW LATENCY";
    constexpr const char* kVibrationLabel  = "VIBRATION";
}

} // namespace game


