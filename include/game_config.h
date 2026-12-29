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
    Armory,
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
    Cancel,
    Throw,
    Disguise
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
    Suspicious = 1, // yellow: noticed something
    Searching = 2,  // orange: investigating last known position / noise
    Alert = 3,      // red: actively chasing the player
};

enum class GuardKind : uint8_t {
    Guard = 0,
    Dog = 1,
    Captain = 2,
    Camera = 3,
    Warden = 4,
};

enum class Objective : uint8_t {
    Escape = 0,
    StealRelic = 1,
    Ghost = 2,
    Rescue = 3,
};

// Room legitimacy tags. A guard uniform lets you blend in at range in PUBLIC
// and PATROL rooms, is extra weak in PATROL (own zone, suspicion builds slower)
// and fails completely in RESTRICTED rooms (foreign zone).
enum class ZoneTag : uint8_t {
    Public = 0,
    Patrol = 1,
    Restricted = 2,
};

enum class DisguiseKind : uint8_t {
    None = 0,
    Guard = 1,
};

enum class Mutator : uint8_t {
    SharpEars = 0,
    Greed = 1,
    IronNerves = 2,
    Hunters = 3,
    Crowded = 4,
    Quiet = 5,
    Count = 6,
};

struct MutatorDef { const char* name; const char* desc; };
constexpr MutatorDef kMutatorDefs[(int)Mutator::Count] = {
    { "SHARP EARS",  "GUARDS HEAR 60% FURTHER" },
    { "GREED",       "LOOT WORTH x2, -1 MAX HP" },
    { "IRON NERVES", "SUSPICION BUILDS 25% SLOWER" },
    { "HUNTERS",     "GUARDS MOVE 15% FASTER" },
    { "CROWDED",     "+1 GUARD AND +2 LOOT" },
    { "QUIET",       "NOISE RADIUS 30% SMALLER" },
};

enum class Gadget : int {
    StonePouch = 0,
    SilentBoots = 1,
    GoldenTouch = 2,
    IronVest = 3,
    Count = 4,
};

struct GadgetDef { const char* name; const char* desc; int cost; };
constexpr GadgetDef kGadgetDefs[(int)Gadget::Count] = {
    { "STONE POUCH",  "+2 THROWING STONES EACH FLOOR",   150 },
    { "SILENT BOOTS", "SNEAKING MAKES HALF THE NOISE",   250 },
    { "GOLDEN TOUCH", "+25% GOLD FROM LOOT",             300 },
    { "IRON VEST",    "+1 MAX HP",                       400 },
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
    constexpr const char* kMetaGold           = "profile.metaGold";
    constexpr const char* kMetaUnlocked       = "profile.metaUnlocked";
    constexpr const char* kMetaSelected       = "profile.metaSelected";
    constexpr const char* kMetaRuns           = "profile.metaRuns";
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
    { 2, 1, 2.2f, 1.35f, 5.5f, 40.0f, 2.0f, 2.5f, 5, 6, 2 },
    // Normal
    { 3, 1, 2.6f, 1.45f, 6.2f, 45.0f, 1.35f, 2.0f, 4, 5, 1 },
    // Hard
    { 4, 1, 3.0f, 1.55f, 7.0f, 50.0f, 0.9f, 1.6f, 3, 5, 1 },
};

inline const DifficultyPreset& Preset(Difficulty d) {
    int i = static_cast<int>(d);
    if (i < 0 || i > 2) i = 1;
    return kDifficultyPresets[i];
}

// --- Biomes ---------------------------------------------------
struct BiomeDef {
    const char* name;
    lightfeather::Color bg, wall, wallTop, floorA, floorB, shadowA, shadowB;
    float shadowRoomChance;   // 0..1
    float shadowCorridorChance; // 0..1
    int dogPercent;           // chance a guard is replaced by a dog
    int cameraCount;          // static sweeping cameras
    int exitCount;            // number of exits on the floor
};

inline const BiomeDef& BiomeDefs(int index) {
    static constexpr BiomeDef kBiomes[] = {
        // 0: THE MANOR (floors 1-2)
        { "MANOR", {0.05f,0.06f,0.08f,1}, {0.20f,0.19f,0.24f,1}, {0.29f,0.27f,0.34f,1},
          {0.15f,0.14f,0.17f,1}, {0.17f,0.16f,0.19f,1}, {0.08f,0.08f,0.11f,1}, {0.09f,0.09f,0.12f,1},
          0.72f, 0.07f, 0, 0, 2 },
        // 1: THE CELLARS (floors 3-4)
        { "CELLARS", {0.03f,0.06f,0.06f,1}, {0.15f,0.23f,0.22f,1}, {0.22f,0.33f,0.31f,1},
          {0.11f,0.16f,0.15f,1}, {0.13f,0.18f,0.17f,1}, {0.05f,0.08f,0.09f,1}, {0.06f,0.09f,0.10f,1},
          0.90f, 0.11f, 0, 0, 2 },
        // 2: THE KENNELS (floors 5-6)
        { "KENNELS", {0.06f,0.05f,0.05f,1}, {0.26f,0.21f,0.18f,1}, {0.36f,0.30f,0.25f,1},
          {0.18f,0.15f,0.13f,1}, {0.20f,0.17f,0.15f,1}, {0.10f,0.08f,0.08f,1}, {0.11f,0.09f,0.09f,1},
          0.45f, 0.04f, 45, 0, 2 },
        // 3: THE GALLERY (floor 7)
        { "GALLERY", {0.04f,0.05f,0.08f,1}, {0.24f,0.25f,0.32f,1}, {0.34f,0.36f,0.45f,1},
          {0.17f,0.18f,0.23f,1}, {0.19f,0.20f,0.25f,1}, {0.09f,0.10f,0.14f,1}, {0.10f,0.11f,0.15f,1},
          0.35f, 0.03f, 0, 2, 2 },
        // 4: THE VAULT (floor 8, boss)
        { "THE VAULT", {0.07f,0.05f,0.03f,1}, {0.28f,0.22f,0.12f,1}, {0.40f,0.32f,0.16f,1},
          {0.17f,0.14f,0.10f,1}, {0.19f,0.16f,0.12f,1}, {0.08f,0.07f,0.06f,1}, {0.09f,0.08f,0.07f,1},
          0.50f, 0.05f, 0, 1, 1 },
    };
    if (index < 0 || index > 4) index = 0;
    return kBiomes[index];
}

inline int BiomeIndexForFloor(int floor) {
    if (floor <= 2) return 0;
    if (floor <= 4) return 1;
    if (floor <= 6) return 2;
    if (floor == 7) return 3;
    return 4;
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

    // --- Perception / suspicion ---
    constexpr float kSuspicionNoticeThreshold = 0.12f;
    constexpr float kSuspicionSearchThreshold = 0.50f;
    constexpr float kSearchTime = 5.0f;        // seconds searching the last known spot
    constexpr float kAlertSearchTime = 4.0f;   // seconds of chase after losing sight
    constexpr float kNoiseSuspicion = 0.55f;   // suspicion from a loud noise (never Alert by itself)
    constexpr float kNoiseSearchTime = 4.5f;

    // --- Noise / tools ---
    constexpr float kNoiseSneak = 1.3f;        // hearing radius when sneaking (tiles)
    constexpr float kNoiseRun = 4.3f;          // hearing radius when running (tiles)
    constexpr float kBaseStones = 3;
    constexpr float kThrowRange = 5.5f;
    constexpr float kStoneNoiseRadius = 6.5f;
    constexpr float kStoneTravelTime = 0.38f;
    constexpr float kStoneSuspicion = 0.60f;
    constexpr float kPickpocketRange = 1.05f;
    constexpr float kNpcInteractRange = 1.05f;

    // --- Guard kinds ---
    constexpr float kDogViewDist = 4.2f;
    constexpr float kDogViewAngleDeg = 62.0f;
    constexpr float kDogSmellRadius = 2.2f;
    constexpr float kDogHearingMul = 2.0f;
    constexpr float kDogSpeedMul = 1.35f;
    constexpr float kCameraViewDist = 7.5f;
    constexpr float kCameraViewAngleDeg = 32.0f;
    constexpr float kCameraSpinSpeed = 0.75f;  // rad/sec
    constexpr float kCaptainViewBonus = 0.6f;
    constexpr float kWardenViewMul = 1.25f;
    constexpr float kWardenSpeedMul = 1.18f;
    constexpr float kPropagateAlertRadius = 8.0f;

    // --- Alarm / escalation ---
    constexpr float kAlarmDuration = 18.0f;    // seconds until reinforcements arrive
    constexpr int   kAlarmStrikesPerReinforcement = 2; // strikes before +1 guard next floor
    constexpr int   kMaxFloorReinforcements = 4;
    constexpr int   kObjectiveBonus = 75;
    constexpr int   kRescueBonus = 25;

    // --- Guard uniform (disguise) ---
    constexpr float kDisguiseDuration = 12.0f;          // seconds per uniform (one use)
    constexpr float kDisguiseBreakBuffer = 0.4f;        // grace seconds before running / restricted burns it
    constexpr float kDisguiseCloseRange = 1.5f;         // tiles: human guards always notice you this close
    constexpr float kDisguiseCloseRangeDetection = 1.15f;// close-range detection rate multiplier
    constexpr float kDisguisePatrolDetectMul = 0.6f;    // own zone (patrol): suspicion grows slower
    constexpr float kDisguiseForeignBuildMul = 1.5f;    // foreign zone (restricted): suspicion grows faster
    constexpr float kDisguiseTickWindow = 3.0f;         // ticking sound during the last seconds
    constexpr float kDisguisePickupRange = 1.05f;
    constexpr float kDisguiseToastSeconds = 1.8f;
    constexpr float kDisguiseNoticeCooldown = 2.6f;
    constexpr int   kDisguiseBlownStrikes = 2;          // alarm strikes when unmasked (normal alert = 1)
    constexpr float kDisguiseBlownAlarmTime = 10.0f;    // faster reinforcements when unmasked (normal = 18s)
    constexpr float kDisguiseBlownPropagateMul = 1.5f;  // alert shout carries further
    constexpr int   kDisguisePerFloorMin = 1;
    constexpr int   kDisguisePerFloorMax = 2;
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
        { GameAction::Throw,     "THROW"      },
        { GameAction::Disguise,  "DISGUISE"   },
        { GameAction::Cancel,    "CANCEL"     },
    };
    constexpr int kControlRowCount = 9;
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

    // New feature colours
    constexpr lightfeather::Color kGuardNotice { 1.00f, 0.86f, 0.22f, 1.00f }; // yellow
    constexpr lightfeather::Color kGuardSearch { 1.00f, 0.55f, 0.12f, 1.00f }; // orange
    constexpr lightfeather::Color kGuardChase  { 1.00f, 0.22f, 0.22f, 1.00f }; // red
    constexpr lightfeather::Color kDogBody     { 0.62f, 0.42f, 0.24f, 1.00f };
    constexpr lightfeather::Color kCaptainBody { 1.00f, 0.70f, 0.30f, 1.00f };
    constexpr lightfeather::Color kCameraBody  { 0.62f, 0.66f, 0.80f, 1.00f };
    constexpr lightfeather::Color kWardenBody  { 0.78f, 0.25f, 0.62f, 1.00f };
    constexpr lightfeather::Color kRelic       { 0.78f, 0.42f, 1.00f, 1.00f };
    constexpr lightfeather::Color kRelicGlow   { 0.60f, 0.30f, 1.00f, 0.22f };
    constexpr lightfeather::Color kNpcBody     { 0.35f, 0.92f, 0.68f, 1.00f };
    constexpr lightfeather::Color kNpcCage     { 0.50f, 0.52f, 0.58f, 1.00f };
    constexpr lightfeather::Color kStone       { 0.88f, 0.90f, 0.96f, 1.00f };
    constexpr lightfeather::Color kKey         { 1.00f, 0.90f, 0.30f, 1.00f };
    constexpr lightfeather::Color kLockedExit  { 1.00f, 0.30f, 0.30f, 1.00f };
    constexpr lightfeather::Color kLockedGlow  { 1.00f, 0.25f, 0.25f, 0.22f };
    constexpr lightfeather::Color kExposed     { 1.00f, 0.16f, 0.12f, 0.26f };
    constexpr lightfeather::Color kCover       { 0.20f, 0.80f, 0.55f, 0.22f };
    constexpr lightfeather::Color kDetHidden   { 0.35f, 0.82f, 0.55f, 1.00f };
    constexpr lightfeather::Color kDetNotice   { 1.00f, 0.86f, 0.22f, 1.00f };
    constexpr lightfeather::Color kDetSearch   { 1.00f, 0.55f, 0.12f, 1.00f };
    constexpr lightfeather::Color kDetAlert    { 1.00f, 0.22f, 0.22f, 1.00f };
    constexpr lightfeather::Color kDetInLight  { 0.72f, 0.78f, 0.86f, 1.00f };
    constexpr lightfeather::Color kAlarm       { 1.00f, 0.28f, 0.28f, 1.00f };

    // Disguise / zones
    constexpr lightfeather::Color kDisguise      { 1.00f, 0.66f, 0.26f, 1.00f };
    constexpr lightfeather::Color kDisguiseBody  { 0.95f, 0.50f, 0.24f, 1.00f };
    constexpr lightfeather::Color kDisguiseSneak { 0.72f, 0.40f, 0.22f, 1.00f };
    constexpr lightfeather::Color kDisguiseCap   { 0.16f, 0.20f, 0.30f, 1.00f };
    constexpr lightfeather::Color kDisguiseGlow  { 1.00f, 0.62f, 0.22f, 0.22f };
    constexpr lightfeather::Color kDisguiseBroke { 1.00f, 0.38f, 0.42f, 1.00f };
    constexpr lightfeather::Color kLocker        { 0.30f, 0.28f, 0.32f, 1.00f };
    constexpr lightfeather::Color kLockerTop     { 0.44f, 0.40f, 0.38f, 1.00f };
    constexpr lightfeather::Color kZonePatrol    { 0.28f, 0.55f, 1.00f, 0.10f };
    constexpr lightfeather::Color kZoneRestricted{ 1.00f, 0.22f, 0.35f, 0.16f };
    constexpr lightfeather::Color kZonePublicText    { 0.55f, 0.85f, 0.95f, 1.00f };
    constexpr lightfeather::Color kZonePatrolText    { 0.45f, 0.70f, 1.00f, 1.00f };
    constexpr lightfeather::Color kZoneRestrictedText{ 1.00f, 0.40f, 0.45f, 1.00f };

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
    constexpr const char* kArmory         = "ARMORY";
    constexpr const char* kArmorySub      = "SPEND BANKED GOLD ON PERMANENT GADGETS";
    constexpr const char* kArmoryHint     = "ENTER EQUIP / BUY   ESC BACK";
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
    constexpr const char* kDetectionLabel = "DETECTION";
    constexpr const char* kNoticedLabel   = "NOTICED";
    constexpr const char* kSearchingLabel = "SEARCHING";
    constexpr const char* kChaseLabel     = "CHASE";
    constexpr const char* kInLightLabel   = "IN LIGHT";
    constexpr const char* kStonesLabel    = "STONES";
    constexpr const char* kKeyLabel       = "KEY";
    constexpr const char* kObjectiveLabel = "OBJECTIVE";
    constexpr const char* kMutatorsLabel  = "MUTATORS";
    constexpr const char* kKeyNotNeeded   = "--";
    constexpr const char* kKeyNeeded      = "LOCKED";
    constexpr const char* kKeyHave        = "STOLEN";
    constexpr const char* kObjEscape      = "ESCAPE";
    constexpr const char* kObjRelic       = "STEAL RELIC";
    constexpr const char* kObjGhost       = "GHOST RUN";
    constexpr const char* kObjRescue      = "RESCUE PRISONER";
    constexpr const char* kAlarmLabel     = "ALARM";
    constexpr const char* kLockedHint     = "EXIT LOCKED - PICKPOCKET THE KEY CARRIER";
    constexpr const char* kRelicHint      = "STEAL THE RELIC BEFORE ESCAPING";
    constexpr const char* kNpcHint        = "FREE THE PRISONER BEFORE ESCAPING";
    constexpr const char* kKeyHint        = "SNEAK BEHIND THE KEY CARRIER AND PRESS INTERACT";
    constexpr const char* kNoStonesHint   = "NO STONES LEFT";
    constexpr const char* kStealKeyHint   = "SNEAK UP FROM BEHIND TO STEAL THE KEY";
    constexpr const char* kFloorIntro     = "FLOOR %d / %d";
    constexpr const char* kSneakHint      = "SHIFT SNEAK  Q THROW  R DISGUISE  E USE  ESC PAUSE";
    constexpr const char* kZoneNames[]    = { "PUBLIC", "PATROL", "RESTRICTED" };
    constexpr const char* kZoneLabel      = "ZONE";
    constexpr const char* kDisguiseLabel  = "DISGUISE";
    constexpr const char* kDisguiseNone   = "NONE";
    constexpr const char* kDisguiseReady  = "READY [R]";
    constexpr const char* kDisguiseName   = "GUARD UNIFORM";
    constexpr const char* kDisguiseTaken  = "UNIFORM TAKEN";
    constexpr const char* kDisguiseActivated = "DISGUISED!";
    constexpr const char* kDisguiseReadyHint = "PRESS R TO WEAR THE GUARD UNIFORM";
    constexpr const char* kDisguiseSlotFull  = "DISGUISE SLOT FULL - PRESS R TO WEAR IT";
    constexpr const char* kDisguiseNoSlot    = "NO DISGUISE - SEARCH LOCKERS";
    constexpr const char* kDisguiseAlreadyOn = "DISGUISE ALREADY ACTIVE";
    constexpr const char* kDisguiseOnHint    = "UNIFORM ON: NO RUNNING / THROWING, AVOID CLOSE RANGE";
    constexpr const char* kDisguiseRestrictedWarn = "RESTRICTED ZONE - UNIFORM WILL FAIL";
    constexpr const char* kDisguiseFaded     = "DISGUISE FADED";
    constexpr const char* kDisguiseRunning   = "DISGUISE TORN - NO RUNNING";
    constexpr const char* kDisguiseAttack    = "DISGUISE DROPPED - ATTACK";
    constexpr const char* kDisguiseHurt      = "DISGUISE RUINED - HURT";
    constexpr const char* kDisguiseRestricted = "DISGUISE FAILED - RESTRICTED ZONE";
    constexpr const char* kDisguiseBlown     = "DISGUISE BLOWN!";
    constexpr const char* kDisguiseBlownHint = "UNIFORM BLOWN - ALARM ESCALATED";
    constexpr const char* kDisguiseCloseHint = "CLOSE RANGE - A GUARD IS LOOKING AT YOU";
    constexpr const char* kDisguisePickPrompt = "PRESS E TO TAKE GUARD UNIFORM";
    constexpr const char* kDisguiseSlotPrompt = "DISGUISE READY - PRESS R TO WEAR (SLOT FULL)";
    constexpr const char* kDisguiseIntroHint  = "UNIFORM: HIDES YOU IN PUBLIC/PATROL, FAILS IN RESTRICTED, CLOSE RANGE REVEALS";
    constexpr const char* kDisguiseToastDropped = "DISGUISE DROPPED";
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

