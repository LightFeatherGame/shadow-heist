#include "stealth_game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace lightfeather;
namespace rul = game::Rules;

static float Len2(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
static Vec2 Norm2(Vec2 v) { float l = Len2(v); return (l > 0.0001f) ? Vec2{ v.x / l, v.y / l } : Vec2{ 0,0 }; }
static float Dot2(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }

Tile StealthGame::GetTile(int x, int y) const {
    if (x < 0 || y < 0 || x >= m_mapW || y >= m_mapH) return Tile::Wall;
    return m_map[TileIndex(x, y)];
}
void StealthGame::SetTile(int x, int y, Tile t) {
    if (x < 0 || y < 0 || x >= m_mapW || y >= m_mapH) return;
    m_map[TileIndex(x, y)] = t;
}
bool StealthGame::IsSolid(int tx, int ty) const {
    Tile t = GetTile(tx, ty);
    return t == Tile::Wall;
}
Vec2 StealthGame::TileCenter(int x, int y) const {
    return { static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f };
}

bool StealthGame::CanWalk(float x, float y, float radius) const {
    // check the 4 corners of the bounding circle against solid tiles
    const float r = radius;
    const int minX = static_cast<int>(std::floor(x - r));
    const int maxX = static_cast<int>(std::floor(x + r));
    const int minY = static_cast<int>(std::floor(y - r));
    const int maxY = static_cast<int>(std::floor(y + r));
    for (int ty = minY; ty <= maxY; ++ty) {
        for (int tx = minX; tx <= maxX; ++tx) {
            if (!IsSolid(tx, ty)) continue;
            // AABB of tile vs circle center
            float cx = Clamp(x, static_cast<float>(tx), static_cast<float>(tx + 1));
            float cy = Clamp(y, static_cast<float>(ty), static_cast<float>(ty + 1));
            float dx = x - cx;
            float dy = y - cy;
            if (dx * dx + dy * dy < r * r) return false;
        }
    }
    return true;
}

bool StealthGame::HasLineOfSight(const Vec2& a, const Vec2& b) const {
    // DDA/grid raycast
    Vec2 d = b - a;
    float dist = Len2(d);
    if (dist < 0.001f) return true;
    Vec2 step = { d.x / dist, d.y / dist };
    float t = 0.0f;
    while (t < dist) {
        Vec2 p = a + step * t;
        int tx = static_cast<int>(std::floor(p.x));
        int ty = static_cast<int>(std::floor(p.y));
        if (IsSolid(tx, ty)) return false;
        t += 0.2f;
    }
    return true;
}

float StealthGame::TileVisibility(int tx, int ty) const {
    Tile t = GetTile(tx, ty);
    if (t == Tile::Shadow) return rul::kShadowVisibility;
    return rul::kLightVisibility;
}

Vec2 StealthGame::RandomFloorPos() {
    for (int i = 0; i < 500; ++i) {
        int x = RandInt(m_rng, 1, m_mapW - 2);
        int y = RandInt(m_rng, 1, m_mapH - 2);
        Tile t = GetTile(x, y);
        if (t == Tile::Floor || t == Tile::Shadow) return TileCenter(x, y);
    }
    return { 2.5f, 2.5f };
}

static void CarveRoom(std::vector<Tile>& map, int W, int H, int x, int y, int w, int h) {
    for (int yy = y; yy < y + h && yy < H - 1; ++yy) {
        for (int xx = x; xx < x + w && xx < W - 1; ++xx) {
            if (xx <= 0 || yy <= 0) continue;
            map[yy * W + xx] = Tile::Floor;
        }
    }
}

static void CarveCorridorH(std::vector<Tile>& map, int W, int H, int x1, int x2, int y) {
    if (y <= 0 || y >= H - 1) return;
    int a = (std::min)(x1, x2);
    int b = (std::max)(x1, x2);
    for (int x = a; x <= b; ++x) {
        if (x <= 0 || x >= W - 1) continue;
        map[y * W + x] = Tile::Floor;
        if (y + 1 < H - 1) map[(y + 1) * W + x] = Tile::Floor;
    }
}
static void CarveCorridorV(std::vector<Tile>& map, int W, int H, int y1, int y2, int x) {
    if (x <= 0 || x >= W - 1) return;
    int a = (std::min)(y1, y2);
    int b = (std::max)(y1, y2);
    for (int y = a; y <= b; ++y) {
        if (y <= 0 || y >= H - 1) continue;
        map[y * W + x] = Tile::Floor;
        if (x + 1 < W - 1) map[y * W + (x + 1)] = Tile::Floor;
    }
}

void StealthGame::GenerateMap() {
    m_map.assign(m_mapW * m_mapH, Tile::Wall);
    m_seen.assign(m_mapW * m_mapH, 0);

    struct Room { int x,y,w,h; Vec2 center() const { return { x + w*0.5f, y + h*0.5f }; } };
    std::vector<Room> rooms;
    const int roomCount = RandInt(m_rng, rul::kMinRooms, rul::kMaxRooms);
    for (int i = 0; i < roomCount * 8 && static_cast<int>(rooms.size()) < roomCount; ++i) {
        int w = RandInt(m_rng, rul::kRoomMinSize, rul::kRoomMaxSize);
        int h = RandInt(m_rng, rul::kRoomMinSize, rul::kRoomMaxSize);
        int x = RandInt(m_rng, 1, m_mapW - w - 2);
        int y = RandInt(m_rng, 1, m_mapH - h - 2);
        Room r{ x,y,w,h };
        bool ok = true;
        for (auto& o : rooms) {
            if (x < o.x + o.w + 2 && x + w + 2 > o.x && y < o.y + o.h + 2 && y + h + 2 > o.y) { ok = false; break; }
        }
        if (!ok) continue;
        CarveRoom(m_map, m_mapW, m_mapH, x, y, w, h);
        if (!rooms.empty()) {
            Vec2 a = rooms.back().center();
            Vec2 b = r.center();
            if (RandInt(m_rng, 0, 1) == 0) {
                CarveCorridorH(m_map, m_mapW, m_mapH, (int)a.x, (int)b.x, (int)a.y);
                CarveCorridorV(m_map, m_mapW, m_mapH, (int)a.y, (int)b.y, (int)b.x);
            } else {
                CarveCorridorV(m_map, m_mapW, m_mapH, (int)a.y, (int)b.y, (int)a.x);
                CarveCorridorH(m_map, m_mapW, m_mapH, (int)a.x, (int)b.x, (int)b.y);
            }
        }
        rooms.push_back(r);
    }

    // Ensure at least 2 rooms
    if (rooms.size() < 2) {
        CarveRoom(m_map, m_mapW, m_mapH, 2, 2, 6, 5);
        CarveRoom(m_map, m_mapW, m_mapH, m_mapW - 9, m_mapH - 7, 6, 5);
        CarveCorridorH(m_map, m_mapW, m_mapH, 5, m_mapW - 6, m_mapH / 2);
        rooms.clear();
        rooms.push_back({2,2,6,5});
        rooms.push_back({m_mapW-9, m_mapH-7, 6, 5});
    }

    // Place shadow patches (stealth zones) in some rooms
    for (size_t i = 1; i < rooms.size(); ++i) {
        if (RandInt(m_rng, 0, 100) > 70) continue;
        auto& r = rooms[i];
        int sx = r.x + RandInt(m_rng, 0, (std::max)(0, r.w - 3));
        int sy = r.y + RandInt(m_rng, 0, (std::max)(0, r.h - 3));
        int sw = RandInt(m_rng, 2, (std::max)(2, r.w - 2));
        int sh = RandInt(m_rng, 2, (std::max)(2, r.h - 2));
        for (int yy = sy; yy < sy + sh && yy < r.y + r.h; ++yy) {
            for (int xx = sx; xx < sx + sw && xx < r.x + r.w; ++xx) {
                if (GetTile(xx, yy) == Tile::Floor) SetTile(xx, yy, Tile::Shadow);
            }
        }
    }
    // Some corridor shadows
    for (int y = 1; y < m_mapH - 1; ++y) {
        for (int x = 1; x < m_mapW - 1; ++x) {
            if (GetTile(x, y) == Tile::Floor && RandInt(m_rng, 0, 100) < 6) SetTile(x, y, Tile::Shadow);
        }
    }

    // Player start in first room, exit in last room
    m_playerPos = rooms.front().center();
    m_playerPos.x = std::floor(m_playerPos.x) + 0.5f;
    m_playerPos.y = std::floor(m_playerPos.y) + 0.5f;
    m_exitPos = rooms.back().center();
    m_exitPos.x = std::floor(m_exitPos.x) + 0.5f;
    m_exitPos.y = std::floor(m_exitPos.y) + 0.5f;
    SetTile(static_cast<int>(m_exitPos.x), static_cast<int>(m_exitPos.y), Tile::Exit);

    // Place loot and medkits
    m_loot.clear();
    m_medkits.clear();
    const auto& preset = game::Preset(m_difficulty);
    int lootCount = preset.lootCount + RandInt(m_rng, 0, 2);
    for (int i = 0; i < lootCount; ++i) {
        LootItem it;
        // place in random room that isn't the player start
        const Room& r = rooms[RandInt(m_rng, 1, static_cast<int>(rooms.size()) - 1)];
        it.pos = { r.x + RandFloat(m_rng, 0.8f, r.w - 0.8f), r.y + RandFloat(m_rng, 0.8f, r.h - 0.8f) };
        it.big = (RandInt(m_rng, 0, 100) < 25);
        it.value = it.big ? rul::kBigGoldValue : rul::kGoldValue;
        it.taken = false;
        // don't place on exit
        if (Len2(it.pos - m_exitPos) < 1.0f) continue;
        m_loot.push_back(it);
    }
    for (int i = 0; i < preset.medkitCount; ++i) {
        const Room& r = rooms[RandInt(m_rng, 1, static_cast<int>(rooms.size()) - 1)];
        Medkit m;
        m.pos = { r.x + RandFloat(m_rng, 0.8f, r.w - 0.8f), r.y + RandFloat(m_rng, 0.8f, r.h - 0.8f) };
        m.taken = false;
        m_medkits.push_back(m);
    }

    // Guards
    m_guards.clear();
    int guardCount = preset.guardCountBase + (m_floor - 1) * preset.guardCountPerFloor;
    guardCount = (std::min)(guardCount, 12);
    for (int i = 0; i < guardCount; ++i) {
        Guard g;
        // pick a room other than the first
        int roomIdx = RandInt(m_rng, 1, static_cast<int>(rooms.size()) - 1);
        const Room& r = rooms[roomIdx];
        g.pos = { r.x + r.w * 0.5f, r.y + r.h * 0.5f };
        // build a patrol: roam around a few rooms/points
        g.patrol.clear();
        g.patrol.push_back(r.center());
        // add 1-3 more patrol points from nearby/random rooms
        int extra = RandInt(m_rng, 1, 3);
        for (int k = 0; k < extra; ++k) {
            const Room& r2 = rooms[RandInt(m_rng, 0, static_cast<int>(rooms.size()) - 1)];
            Vec2 p = r2.center();
            // avoid placing patrol points right on player start
            if (Len2(p - m_playerPos) < 3.0f) continue;
            g.patrol.push_back(p);
        }
        if (g.patrol.empty()) g.patrol.push_back(g.pos);
        g.waypoint = 0;
        g.facing = { 1.0f, 0.0f };
        g.lastKnownPos = g.pos;
        g.state = GuardState::Patrol;
        g.suspicion = 0.0f;
        g.loseSight = 0.0f;
        g.alertFlash = 0.0f;
        // don't spawn too close to player
        if (Len2(g.pos - m_playerPos) < 5.0f) {
            // move to another room center
            const Room& r2 = rooms.back();
            g.pos = r2.center();
            g.patrol[0] = r2.center();
        }
        m_guards.push_back(g);
    }
}

void StealthGame::NewRun() {
    const auto& preset = game::Preset(m_difficulty);
    m_maxHp = preset.playerHp;
    m_hp = m_maxHp;
    m_gold = 0;
    m_floor = 1;
    m_damageCooldown = 0.0f;
    m_floatTexts.clear();
    BuildFloor(m_floor);
}

void StealthGame::BuildFloor(int floor) {
    m_floor = floor;
    GenerateMap();
    m_floorIntroTimer = game::Timing::kFloorIntroSeconds;
    m_onExit = false;
    m_playerHidden = false;
    m_floatTexts.clear();
    // reveal around player start
    UpdateVisibility();
}

void StealthGame::SpawnFloatText(const Vec2& pos, const std::string& text, const Color& color) {
    FloatText ft;
    ft.pos = pos;
    ft.text = text;
    ft.life = 1.2f;
    ft.maxLife = 1.2f;
    ft.color = color;
    m_floatTexts.push_back(ft);
}

void StealthGame::DamagePlayer(int amount) {
    if (m_damageCooldown > 0.0f) return;
    m_hp -= amount;
    m_damageCooldown = rul::kCatchCooldown;
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.8f, 0.6f, 0.25f);
    SpawnFloatText(m_playerPos, "-HP", game::Colors::kHudWarn);
    if (m_hp <= 0) {
        m_hp = 0;
        m_screen = Screen::GameOver;
        m_endScreenTimer = game::Timing::kEndScreenLockoutSeconds;
        if (m_gold > m_highScore) m_highScore = m_gold;
        if (m_floor > m_bestFloor) m_bestFloor = m_floor;
        RequestConfigSave();
        StopVibration(m_engine->GetInput());
    }
}

void StealthGame::UpdateVisibility() {
    // mark all visible as seen
    for (int y = 0; y < m_mapH; ++y) {
        for (int x = 0; x < m_mapW; ++x) {
            uint8_t& v = m_seen[TileIndex(x, y)];
            if (v == 2) v = 1;
        }
    }
    // reveal around player with raycast FOV
    const float radius = 8.5f;
    const int rays = 120;
    for (int i = 0; i < rays; ++i) {
        float a = (6.2831853f * static_cast<float>(i)) / static_cast<float>(rays);
        float cs = std::cos(a);
        float sn = std::sin(a);
        for (float t = 0.0f; t <= radius; t += 0.35f) {
            int tx = static_cast<int>(std::floor(m_playerPos.x + cs * t));
            int ty = static_cast<int>(std::floor(m_playerPos.y + sn * t));
            if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) break;
            m_seen[TileIndex(tx, ty)] = 2;
            if (IsSolid(tx, ty)) break;
        }
    }
    // always reveal player tile
    int px = static_cast<int>(std::floor(m_playerPos.x));
    int py = static_cast<int>(std::floor(m_playerPos.y));
    if (px >= 0 && py >= 0 && px < m_mapW && py < m_mapH) m_seen[TileIndex(px, py)] = 2;
}

void StealthGame::UpdatePlayer(float dt, Input& input) {
    Vec2 move{ 0.0f, 0.0f };
    if (input.IsActionDown(game::Aid(GameAction::MoveLeft)))  move.x -= 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveRight))) move.x += 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveUp)))    move.y -= 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveDown)))  move.y += 1.0f;

    // analog stick support
    // (axis bindings are handled as actions by engine; Move actions give digital. Use value for smoothness.)
    float leftMag = Len2(move);
    if (leftMag > 1.0f) { move.x /= leftMag; move.y /= leftMag; leftMag = 1.0f; }

    m_sneaking = input.IsActionDown(game::Aid(GameAction::Sneak));
    float speed = rul::kPlayerSpeed * (m_sneaking ? rul::kSneakMul : 1.0f);

    if (leftMag > 0.001f) {
        Vec2 dir = Norm2(move);
        m_playerFacing = dir;
        m_playerAngle = std::atan2(dir.y, dir.x);

        Vec2 step = { dir.x * speed * dt, dir.y * speed * dt };
        // slide along walls
        float nx = m_playerPos.x + step.x;
        float ny = m_playerPos.y + step.y;
        if (CanWalk(nx, m_playerPos.y, rul::kPlayerRadius)) m_playerPos.x = nx;
        if (CanWalk(m_playerPos.x, ny, rul::kPlayerRadius)) m_playerPos.y = ny;
    }

    // Determine if player is hidden (on shadow tile)
    int tx = static_cast<int>(std::floor(m_playerPos.x));
    int ty = static_cast<int>(std::floor(m_playerPos.y));
    Tile t = GetTile(tx, ty);
    float vis = TileVisibility(tx, ty);
    if (m_sneaking) vis *= rul::kSneakVisibilityMul;
    m_playerHidden = (vis < 0.6f);
    m_onExit = (t == Tile::Exit);

    // Interact: descend on exit
    if (m_onExit && input.ActionPressed(game::Aid(GameAction::Interact))) {
        TryDescend();
    }
}

void StealthGame::TryDescend() {
    if (m_floor >= m_maxFloors) {
        // win
        m_gold += rul::kAllClearBonus;
        m_screen = Screen::Victory;
        m_endScreenTimer = game::Timing::kEndScreenLockoutSeconds;
        if (m_gold > m_highScore) m_highScore = m_gold;
        if (m_floor > m_bestFloor) m_bestFloor = m_floor;
        RequestConfigSave();
        if (m_engine) StopVibration(m_engine->GetInput());
        return;
    }
    m_gold += rul::kExitBonusPerFloor;
    BuildFloor(m_floor + 1);
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.2f, 0.4f, 0.12f);
}

void StealthGame::UpdateGuards(float dt) {
    const auto& preset = game::Preset(m_difficulty);
    const float viewDist = preset.viewDistance;
    const float viewCos = std::cos(preset.viewAngleDeg * 3.14159265f / 180.0f);
    const float catchDist = rul::kCatchDistance;

    for (auto& g : m_guards) {
        if (g.alertFlash > 0.0f) g.alertFlash -= dt;

        // Determine if guard can see player
        Vec2 toPlayer = m_playerPos - g.pos;
        float distToPlayer = Len2(toPlayer);
        bool canSee = false;
        if (distToPlayer < viewDist) {
            Vec2 dir = (distToPlayer > 0.001f) ? Vec2{ toPlayer.x / distToPlayer, toPlayer.y / distToPlayer } : Vec2{0,0};
            float facingDot = Dot2(Norm2(g.facing), dir);
            if (facingDot >= viewCos) {
                if (HasLineOfSight(g.pos, m_playerPos)) {
                    // visibility factor
                    int ptx = static_cast<int>(std::floor(m_playerPos.x));
                    int pty = static_cast<int>(std::floor(m_playerPos.y));
                    float vis = TileVisibility(ptx, pty);
                    if (m_sneaking) vis *= rul::kSneakVisibilityMul;
                    // distance factor: closer = easier to see
                    float distFactor = 1.0f - (distToPlayer / viewDist);
                    float detection = vis * (0.5f + 0.5f * distFactor);
                    if (detection > 0.18f) canSee = true;
                    // build suspicion
                    if (canSee) {
                        g.lastKnownPos = m_playerPos;
                        g.suspicion += dt * rul::kSuspicionBuildMul * detection * (1.0f / (std::max)(0.1f, preset.suspicionTime));
                        g.loseSight = preset.loseSightTime;
                        if (g.state == GuardState::Patrol) g.state = GuardState::Suspicious;
                    }
                }
            }
        }

        if (!canSee) {
            g.loseSight -= dt;
            if (g.loseSight <= 0.0f) {
                g.suspicion -= dt * rul::kAlertDecayRate;
                if (g.suspicion <= 0.0f) {
                    g.suspicion = 0.0f;
                    g.state = GuardState::Patrol;
                } else if (g.state == GuardState::Alert) {
                    g.state = GuardState::Suspicious;
                }
            }
        }

        if (g.suspicion >= 1.0f) {
            if (g.state != GuardState::Alert) {
                g.alertFlash = 0.4f;
                if (m_engine) PulseVibration(m_engine->GetInput(), 0.4f, 0.2f, 0.12f);
            }
            g.state = GuardState::Alert;
            g.suspicion = 1.0f;
        }

        // Movement
        Vec2 target = g.pos;
        float speed = preset.guardSpeed;
        if (g.state == GuardState::Alert) {
            target = g.lastKnownPos; // chase the player's last seen position
            speed *= preset.alertSpeedMul;
        } else if (g.state == GuardState::Suspicious) {
            target = g.lastKnownPos; // investigate where the player was last seen
            speed *= 0.75f;
        } else {
            // patrol
            if (g.patrol.empty()) g.patrol.push_back(g.pos);
            target = g.patrol[g.waypoint % g.patrol.size()];
            Vec2 toWp = target - g.pos;
            if (Len2(toWp) < 0.25f) {
                g.waypoint = (g.waypoint + 1) % static_cast<int>(g.patrol.size());
                target = g.patrol[g.waypoint];
            }
        }

        Vec2 toTarget = target - g.pos;
        float d = Len2(toTarget);
        if (d > 0.05f) {
            Vec2 dir = { toTarget.x / d, toTarget.y / d };
            // smooth facing
            g.facing = Norm2(Vec2{ g.facing.x + (dir.x - g.facing.x) * (std::min)(1.0f, dt * 6.0f),
                                    g.facing.y + (dir.y - g.facing.y) * (std::min)(1.0f, dt * 6.0f) });
            float moveDist = speed * dt;
            if (moveDist > d) moveDist = d;
            Vec2 step = { dir.x * moveDist, dir.y * moveDist };
            float nx = g.pos.x + step.x;
            float ny = g.pos.y + step.y;
            bool moved = false;
            if (CanWalk(nx, g.pos.y, rul::kGuardRadius)) { g.pos.x = nx; moved = true; }
            if (CanWalk(g.pos.x, ny, rul::kGuardRadius)) { g.pos.y = ny; moved = true; }
            if (!moved && g.state == GuardState::Patrol) {
                // stuck: advance waypoint
                g.waypoint = (g.waypoint + 1) % static_cast<int>((std::max)(1, (int)g.patrol.size()));
            }
        }

        // Catch player
        Vec2 toP = m_playerPos - g.pos;
        if (Len2(toP) < catchDist) {
            DamagePlayer(rul::kCatchDamage);
            // Knock the guard back a bit, but never through walls.
            const Vec2 kb = g.pos - Norm2(toP) * 0.8f;
            if (CanWalk(kb.x, kb.y, rul::kGuardRadius)) g.pos = kb;
            g.lastKnownPos = m_playerPos;
            g.suspicion = 0.6f;
            g.state = GuardState::Suspicious;
            g.loseSight = 1.0f;
        }
    }
}

void StealthGame::CheckPickups(Input& /*input*/) {
    for (auto& it : m_loot) {
        if (it.taken) continue;
        if (Len2(m_playerPos - it.pos) < rul::kPickupRadius) {
            it.taken = true;
            m_gold += it.value;
            SpawnFloatText(it.pos, it.big ? "+75" : "+25", game::Colors::kGold);
            if (m_engine) PulseVibration(m_engine->GetInput(), 0.1f, 0.3f, 0.08f);
        }
    }
    for (auto& m : m_medkits) {
        if (m.taken) continue;
        if (Len2(m_playerPos - m.pos) < rul::kPickupRadius) {
            if (m_hp < m_maxHp) {
                m.taken = true;
                m_hp = (std::min)(m_maxHp, m_hp + rul::kHealAmount);
                SpawnFloatText(m.pos, "+HP", game::Colors::kMedkit);
                if (m_engine) PulseVibration(m_engine->GetInput(), 0.0f, 0.4f, 0.10f);
            }
        }
    }
}

void StealthGame::UpdatePlaying(float dt, Input& input) {
    if (m_floorIntroTimer > 0.0f) {
        m_floorIntroTimer -= dt;
    }
    if (m_damageCooldown > 0.0f) m_damageCooldown -= dt;

    UpdatePlayer(dt, input);
    if (m_screen != Screen::Playing) return; // descended to victory / etc.
    UpdateGuards(dt);
    if (m_screen != Screen::Playing) return; // caught
    CheckPickups(input);
    UpdateVisibility();

    for (auto& ft : m_floatTexts) {
        ft.life -= dt;
        ft.pos.y -= dt * 0.4f;
    }
    m_floatTexts.erase(std::remove_if(m_floatTexts.begin(), m_floatTexts.end(),
        [](const FloatText& f) { return f.life <= 0.0f; }), m_floatTexts.end());
}

