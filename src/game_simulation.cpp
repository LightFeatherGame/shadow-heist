#include "stealth_game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace lightfeather;
namespace rul = game::Rules;
namespace col = game::Colors;
namespace txt = game::Text;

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
    const float r = radius;
    const int minX = static_cast<int>(std::floor(x - r));
    const int maxX = static_cast<int>(std::floor(x + r));
    const int minY = static_cast<int>(std::floor(y - r));
    const int maxY = static_cast<int>(std::floor(y + r));
    for (int ty = minY; ty <= maxY; ++ty) {
        for (int tx = minX; tx <= maxX; ++tx) {
            if (!IsSolid(tx, ty)) continue;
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
        t += 0.15f;
    }
    return true;
}

float StealthGame::TileVisibility(int tx, int ty) const {
    Tile t = GetTile(tx, ty);
    if (t == Tile::Shadow) return rul::kShadowVisibility;
    return rul::kLightVisibility;
}

// ------------------------------------------------------------
// Pathfinding (BFS over walkable tiles)
// ------------------------------------------------------------
bool StealthGame::FindPath(const Vec2& from, const Vec2& to, std::vector<Vec2>& out) const {
    out.clear();
    if (m_map.empty()) return false;
    int sx = (int)std::floor(from.x);
    int sy = (int)std::floor(from.y);
    int tx = (int)std::floor(to.x);
    int ty = (int)std::floor(to.y);
    sx = (std::max)(0, (std::min)(m_mapW - 1, sx));
    sy = (std::max)(0, (std::min)(m_mapH - 1, sy));
    tx = (std::max)(0, (std::min)(m_mapW - 1, tx));
    ty = (std::max)(0, (std::min)(m_mapH - 1, ty));
    static const int kDx[4] = { 1, -1, 0, 0 };
    static const int kDy[4] = { 0, 0, 1, -1 };
    if (IsSolid(tx, ty)) {
        bool fixed = false;
        for (int k = 0; k < 4 && !fixed; ++k) {
            int nx = tx + kDx[k], ny = ty + kDy[k];
            if (!IsSolid(nx, ny)) { tx = nx; ty = ny; fixed = true; }
        }
        if (!fixed) return false;
    }
    const int N = m_mapW * m_mapH;
    const int start = TileIndex(sx, sy);
    const int goal = TileIndex(tx, ty);
    if (start == goal) {
        out.push_back(TileCenter(tx, ty));
        return true;
    }
    std::vector<int> prev(N, -1);
    std::vector<int> queue;
    queue.reserve(256);
    prev[start] = start;
    queue.push_back(start);
    size_t head = 0;
    bool found = false;
    while (head < queue.size()) {
        int cur = queue[head++];
        if (cur == goal) { found = true; break; }
        int cx = cur % m_mapW;
        int cy = cur / m_mapW;
        for (int k = 0; k < 4; ++k) {
            int nx = cx + kDx[k], ny = cy + kDy[k];
            if (nx < 0 || ny < 0 || nx >= m_mapW || ny >= m_mapH) continue;
            if (IsSolid(nx, ny)) continue;
            int ni = TileIndex(nx, ny);
            if (prev[ni] != -1) continue;
            prev[ni] = cur;
            queue.push_back(ni);
        }
    }
    if (!found) return false;
    std::vector<int> rev;
    for (int cur = goal; cur != start; cur = prev[cur]) rev.push_back(cur);
    out.reserve(rev.size());
    for (auto it = rev.rbegin(); it != rev.rend(); ++it) {
        int cx = *it % m_mapW;
        int cy = *it / m_mapW;
        out.push_back({ cx + 0.5f, cy + 0.5f });
    }
    return true;
}

bool StealthGame::MoveGuardTowards(Guard& g, const Vec2& target, float speed, float dt, bool faceTarget) const {
    g.repathTimer -= dt;
    bool needRepath = g.path.empty() || g.pathIndex >= (int)g.path.size() ||
                      g.repathTimer <= 0.0f || Len2(g.pathGoal - target) > 0.6f;
    if (needRepath) {
        std::vector<Vec2> np;
        if (FindPath(g.pos, target, np) && !np.empty()) {
            g.path.swap(np);
            g.pathIndex = 0;
        } else {
            g.path.clear();
            g.pathIndex = 0;
        }
        g.pathGoal = target;
        g.repathTimer = 0.55f;
    }
    while (g.pathIndex < (int)g.path.size() && Len2(g.path[g.pathIndex] - g.pos) < 0.24f) g.pathIndex++;

    Vec2 look = target - g.pos;
    float dTarget = Len2(look);
    bool arrived = dTarget < 0.20f;
    if (faceTarget) {
        if (dTarget > 0.001f) {
            Vec2 nd = { look.x / dTarget, look.y / dTarget };
            float k = (std::min)(1.0f, dt * 9.0f);
            g.facing = Norm2(Vec2{ g.facing.x + (nd.x - g.facing.x) * k, g.facing.y + (nd.y - g.facing.y) * k });
        }
    }
    Vec2 dir = look;
    if (g.pathIndex < (int)g.path.size()) dir = g.path[g.pathIndex] - g.pos;
    float dl = Len2(dir);
    if (arrived) {
        if (!faceTarget && dl > 0.001f) {
            Vec2 nd = { dir.x / dl, dir.y / dl };
            float k = (std::min)(1.0f, dt * 9.0f);
            g.facing = Norm2(Vec2{ g.facing.x + (nd.x - g.facing.x) * k, g.facing.y + (nd.y - g.facing.y) * k });
        }
        return true;
    }
    if (dl < 0.001f) return false;
    Vec2 nd = { dir.x / dl, dir.y / dl };
    if (!faceTarget) {
        float k = (std::min)(1.0f, dt * 9.0f);
        g.facing = Norm2(Vec2{ g.facing.x + (nd.x - g.facing.x) * k, g.facing.y + (nd.y - g.facing.y) * k });
    }
    float moveDist = speed * dt;
    if (g.pathIndex >= (int)g.path.size() && moveDist > dTarget) moveDist = dTarget;
    Vec2 step = { nd.x * moveDist, nd.y * moveDist };
    bool moved = false;
    if (CanWalk(g.pos.x + step.x, g.pos.y, rul::kGuardRadius)) { g.pos.x += step.x; moved = true; }
    if (CanWalk(g.pos.x, g.pos.y + step.y, rul::kGuardRadius)) { g.pos.y += step.y; moved = true; }
    if (!moved) g.repathTimer = 0.0f;
    return false;
}

Vec2 StealthGame::RandomFloorPosFar(float minDistPlayer, float minDistExit) {
    for (int i = 0; i < 400; ++i) {
        int x = RandInt(m_rng, 1, m_mapW - 2);
        int y = RandInt(m_rng, 1, m_mapH - 2);
        Tile t = GetTile(x, y);
        if (t != Tile::Floor && t != Tile::Shadow) continue;
        Vec2 p = TileCenter(x, y);
        if (Len2(p - m_playerPos) < minDistPlayer) continue;
        bool nearExit = false;
        if (minDistExit > 0.0f) {
            for (const auto& e : m_exits) if (Len2(p - e) < minDistExit) { nearExit = true; break; }
        }
        if (nearExit) continue;
        return p;
    }
    Vec2 best = m_rooms.empty() ? Vec2{ 1.5f, 1.5f } : m_rooms.back().Center();
    float bestD = -1.0f;
    for (int y = 1; y < m_mapH - 1; ++y) {
        for (int x = 1; x < m_mapW - 1; ++x) {
            Tile t = GetTile(x, y);
            if (t != Tile::Floor && t != Tile::Shadow) continue;
            Vec2 p = TileCenter(x, y);
            float d = Len2(p - m_playerPos);
            if (d > bestD) { bestD = d; best = p; }
        }
    }
    return best;
}

float StealthGame::GuardViewDist(const Guard& g) const {
    const auto& preset = game::Preset(m_difficulty);
    float d = preset.viewDistance;
    switch (g.kind) {
    case GuardKind::Dog: d = (std::min)(d, rul::kDogViewDist); break;
    case GuardKind::Captain: d += rul::kCaptainViewBonus; break;
    case GuardKind::Camera: d = rul::kCameraViewDist; break;
    case GuardKind::Warden: d *= rul::kWardenViewMul; break;
    default: break;
    }
    return d;
}

float StealthGame::GuardViewHalfAngle(const Guard& g) const {
    const auto& preset = game::Preset(m_difficulty);
    float deg = preset.viewAngleDeg;
    if (g.kind == GuardKind::Dog) deg = rul::kDogViewAngleDeg;
    else if (g.kind == GuardKind::Camera) deg = rul::kCameraViewAngleDeg;
    return deg * 3.14159265f / 180.0f;
}

ZoneTag StealthGame::ZoneAt(const Vec2& p) const {
    int tx = static_cast<int>(std::floor(p.x));
    int ty = static_cast<int>(std::floor(p.y));
    if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) return ZoneTag::Public;
    if (m_zone.size() != m_map.size()) return ZoneTag::Public;
    uint8_t z = m_zone[TileIndex(tx, ty)];
    if (z > static_cast<uint8_t>(ZoneTag::Restricted)) return ZoneTag::Public;
    return static_cast<ZoneTag>(z);
}

// Which guards are currently fooled by the worn uniform? Only human guards
// and captains, and only while the player is outside a restricted zone.
// Dogs (smell/hearing), cameras and the Warden are never fooled.
bool StealthGame::DisguiseFools(const Guard& g) const {
    if (!m_disguiseActive) return false;
    if (g.kind != GuardKind::Guard && g.kind != GuardKind::Captain) return false;
    return ZoneAt(m_playerPos) != ZoneTag::Restricted;
}

float StealthGame::GuardDetection(const Guard& g) const {
    float viewDist = GuardViewDist(g);
    Vec2 toPlayer = m_playerPos - g.pos;
    float dist = Len2(toPlayer);
    if (dist >= viewDist) return 0.0f;
    // Guard uniform: hidden at range, but always noticed in close range
    // (1.5 tiles, any direction, line of sight required).
    if (DisguiseFools(g)) {
        if (dist > rul::kDisguiseCloseRange) return 0.0f;
        if (!HasLineOfSight(g.pos, m_playerPos)) return 0.0f;
        float mul = (ZoneAt(m_playerPos) == ZoneTag::Patrol) ? rul::kDisguisePatrolDetectMul : 1.0f;
        return rul::kDisguiseCloseRangeDetection * mul;
    }
    Vec2 dir = (dist > 0.001f) ? Vec2{ toPlayer.x / dist, toPlayer.y / dist } : Vec2{ 0,0 };
    float dotv = Dot2(Norm2(g.facing), dir);
    bool inCone = (dotv >= std::cos(GuardViewHalfAngle(g)));
    bool smell = (g.kind == GuardKind::Dog && dist < rul::kDogSmellRadius);
    if (!inCone && !smell) return 0.0f;
    float detection = 0.0f;
    // Sight requires an unobstructed line of sight; smell works through walls.
    if (inCone && HasLineOfSight(g.pos, m_playerPos)) {
        int ptx = (int)std::floor(m_playerPos.x);
        int pty = (int)std::floor(m_playerPos.y);
        float vis = TileVisibility(ptx, pty);
        if (m_sneaking) vis *= rul::kSneakVisibilityMul;
        if (g.kind == GuardKind::Dog) vis = (std::max)(vis, 0.55f);
        else if (g.kind == GuardKind::Camera) vis = (std::max)(vis, 0.68f);
        else if (g.kind == GuardKind::Warden) vis = (std::max)(vis, 0.78f);
        float distFactor = 1.0f - (dist / viewDist);
        detection = vis * (0.5f + 0.5f * distFactor);
    }
    if (smell) detection = (std::max)(detection, 0.45f);
    if (g.kind == GuardKind::Camera) detection *= 0.85f;
    if (detection <= 0.18f) return 0.0f;
    return detection;
}

void StealthGame::ActivateDisguise() {
    if (m_disguiseActive || m_disguiseOwned == DisguiseKind::None) return;
    m_disguiseActive = true;
    m_disguiseTimer = rul::kDisguiseDuration;
    m_disguiseBreakTimer = 0.0f;
    m_disguiseNoticeCooldown = 0.0f;
    m_lastTickSecond = 0;
    SpawnFloatText(m_playerPos, txt::kDisguiseActivated, col::kDisguise);
    if (ZoneAt(m_playerPos) == ZoneTag::Restricted) SetHint(txt::kDisguiseRestrictedWarn, 2.4f);
    else SetHint(txt::kDisguiseOnHint, 2.8f);
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.25f, 0.25f, 0.12f);
}

void StealthGame::BreakDisguise(const char* reason) {
    if (!m_disguiseActive) return;
    m_disguiseActive = false;
    m_disguiseOwned = DisguiseKind::None; // single-use: the uniform is spent
    m_disguiseTimer = 0.0f;
    m_disguiseBreakTimer = 0.0f;
    m_lastTickSecond = 0;
    m_disguiseToast = reason;
    m_disguiseToastTimer = rul::kDisguiseToastSeconds;
    SpawnFloatText(m_playerPos, txt::kDisguiseToastDropped, col::kDisguiseBroke);
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.35f, 0.35f, 0.16f);
}

void StealthGame::UpdateDisguise(float dt) {
    if (m_disguiseNoticeCooldown > 0.0f) m_disguiseNoticeCooldown -= dt;
    if (!m_disguiseActive) {
        m_disguiseBreakTimer = 0.0f;
        return;
    }
    m_disguiseTimer -= dt;
    if (m_disguiseTimer < 0.0f) m_disguiseTimer = 0.0f;

    // Early break conditions with a short grace buffer (running / restricted zone).
    const bool running = m_playerMoving && !m_sneaking;
    const bool restricted = (ZoneAt(m_playerPos) == ZoneTag::Restricted);
    if (running || restricted) {
        m_disguiseBreakTimer += dt;
        if (m_disguiseBreakTimer >= rul::kDisguiseBreakBuffer) {
            BreakDisguise(restricted ? txt::kDisguiseRestricted : txt::kDisguiseRunning);
            return;
        }
    } else {
        m_disguiseBreakTimer = 0.0f;
    }

    if (m_disguiseTimer <= 0.0f) {
        BreakDisguise(txt::kDisguiseFaded);
        return;
    }

    // Ticking sound during the final seconds.
    if (m_disguiseTimer <= rul::kDisguiseTickWindow) {
        int sec = static_cast<int>(std::ceil(m_disguiseTimer));
        if (sec >= 1 && sec != m_lastTickSecond) {
            m_lastTickSecond = sec;
            m_audio.PlayTick();
        }
    }

    // Early warning when a fooled guard is starting to notice you up close.
    if (m_disguiseNoticeCooldown <= 0.0f) {
        for (const auto& g : m_guards) {
            if (DisguiseFools(g) && g.suspicion >= rul::kSuspicionNoticeThreshold) {
                SetHint(txt::kDisguiseCloseHint, 2.0f);
                m_disguiseNoticeCooldown = rul::kDisguiseNoticeCooldown;
                break;
            }
        }
    }
}

void StealthGame::AddGuard(GuardKind kind, const Vec2& pos, bool hasKey) {
    Guard g;
    g.kind = kind;
    g.pos = pos;
    g.lastKnownPos = pos;
    g.hasKey = hasKey;
    g.state = GuardState::Patrol;
    g.suspicion = 0.0f;
    g.searchTimer = 0.0f;
    g.timeSinceSeen = 99.0f;
    if (kind == GuardKind::Camera) {
        g.lookAngle = RandFloat(m_rng, 0.0f, 6.2831853f);
        g.spinDir = (RandInt(m_rng, 0, 1) == 0) ? 1.0f : -1.0f;
        g.facing = { std::cos(g.lookAngle), std::sin(g.lookAngle) };
    } else {
        g.facing = { 1.0f, 0.0f };
        g.patrol.push_back(pos);
        if (!m_rooms.empty()) {
            int extra = RandInt(m_rng, 1, (kind == GuardKind::Warden) ? 4 : 3);
            for (int k = 0; k < extra; ++k) {
                int ri = RandInt(m_rng, 0, (int)m_rooms.size() - 1);
                Vec2 p = m_rooms[ri].Center();
                p.x = std::floor(p.x) + 0.5f;
                p.y = std::floor(p.y) + 0.5f;
                if (Len2(p - m_playerPos) < 3.0f) continue;
                g.patrol.push_back(p);
            }
        }
    }
    m_guards.push_back(g);
}

// ------------------------------------------------------------
// Map generation
// ------------------------------------------------------------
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
    m_exposed.assign(m_mapW * m_mapH, 0);
    m_rooms.clear();
    m_exits.clear();
    m_relic = RelicItem{};
    m_npc = RescueNpc{};
    m_stone = ThrownStone{};
    m_noiseRings.clear();
    m_disguises.clear();

    m_biome = game::BiomeIndexForFloor(m_floor);
    const auto& bd = game::BiomeDefs(m_biome);

    const int roomCount = RandInt(m_rng, rul::kMinRooms, rul::kMaxRooms);
    for (int i = 0; i < roomCount * 8 && (int)m_rooms.size() < roomCount; ++i) {
        int w = RandInt(m_rng, rul::kRoomMinSize, rul::kRoomMaxSize);
        int h = RandInt(m_rng, rul::kRoomMinSize, rul::kRoomMaxSize);
        int x = RandInt(m_rng, 1, m_mapW - w - 2);
        int y = RandInt(m_rng, 1, m_mapH - h - 2);
        MapRoom r{ x, y, w, h };
        bool ok = true;
        for (const auto& o : m_rooms) {
            if (x < o.x + o.w + 2 && x + w + 2 > o.x && y < o.y + o.h + 2 && y + h + 2 > o.y) { ok = false; break; }
        }
        if (!ok) continue;
        CarveRoom(m_map, m_mapW, m_mapH, x, y, w, h);
        if (!m_rooms.empty()) {
            Vec2 a = m_rooms.back().Center();
            Vec2 b = r.Center();
            if (RandInt(m_rng, 0, 1) == 0) {
                CarveCorridorH(m_map, m_mapW, m_mapH, (int)a.x, (int)b.x, (int)a.y);
                CarveCorridorV(m_map, m_mapW, m_mapH, (int)a.y, (int)b.y, (int)b.x);
            } else {
                CarveCorridorV(m_map, m_mapW, m_mapH, (int)a.y, (int)b.y, (int)a.x);
                CarveCorridorH(m_map, m_mapW, m_mapH, (int)a.x, (int)b.x, (int)b.y);
            }
        }
        m_rooms.push_back(r);
    }

    if (m_rooms.size() < 2) {
        CarveRoom(m_map, m_mapW, m_mapH, 2, 2, 6, 5);
        CarveRoom(m_map, m_mapW, m_mapH, m_mapW - 9, m_mapH - 7, 6, 5);
        CarveCorridorH(m_map, m_mapW, m_mapH, 5, m_mapW - 6, m_mapH / 2);
        m_rooms.clear();
        m_rooms.push_back({ 2, 2, 6, 5 });
        m_rooms.push_back({ m_mapW - 9, m_mapH - 7, 6, 5 });
    }

    // Shadow patches (stealth cover) depend on the biome.
    for (size_t i = 1; i < m_rooms.size(); ++i) {
        if (RandFloat(m_rng, 0.0f, 1.0f) > bd.shadowRoomChance) continue;
        auto& r = m_rooms[i];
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
    for (int y = 1; y < m_mapH - 1; ++y) {
        for (int x = 1; x < m_mapW - 1; ++x) {
            if (GetTile(x, y) == Tile::Floor && RandFloat(m_rng, 0.0f, 1.0f) < bd.shadowCorridorChance) {
                SetTile(x, y, Tile::Shadow);
            }
        }
    }

    // Player start in the first room.
    m_playerPos = m_rooms.front().Center();
    m_playerPos.x = std::floor(m_playerPos.x) + 0.5f;
    m_playerPos.y = std::floor(m_playerPos.y) + 0.5f;
    SetTile((int)std::floor(m_playerPos.x), (int)std::floor(m_playerPos.y), Tile::Floor);

    // Rooms sorted farthest-first from the start.
    std::vector<int> roomOrder(m_rooms.size());
    for (size_t i = 0; i < m_rooms.size(); ++i) roomOrder[i] = (int)i;
    std::sort(roomOrder.begin(), roomOrder.end(), [&](int a, int b) {
        return Len2(m_rooms[a].Center() - m_playerPos) > Len2(m_rooms[b].Center() - m_playerPos);
    });

    auto roomSpot = [&](const MapRoom& r) -> Vec2 {
        int rx = r.x + RandInt(m_rng, 0, (std::max)(0, r.w - 1));
        int ry = r.y + RandInt(m_rng, 0, (std::max)(0, r.h - 1));
        rx = (std::max)(r.x, (std::min)(r.x + r.w - 1, rx));
        ry = (std::max)(r.y, (std::min)(r.y + r.h - 1, ry));
        if (IsSolid(rx, ry)) { rx = (int)r.Center().x; ry = (int)r.Center().y; }
        return TileCenter(rx, ry);
    };

    // Exits: place in the farthest rooms away from the start.
    int exitCount = (std::max)(1, bd.exitCount);
    for (int i = 0; i < (int)roomOrder.size() && (int)m_exits.size() < exitCount; ++i) {
        const MapRoom& r = m_rooms[roomOrder[i]];
        Vec2 p = r.Center();
        p.x = std::floor(p.x) + 0.5f;
        p.y = std::floor(p.y) + 0.5f;
        if (Len2(p - m_playerPos) < 3.0f) continue;
        bool dup = false;
        for (const auto& e : m_exits) if (Len2(e - p) < 1.0f) { dup = true; break; }
        if (dup) continue;
        SetTile((int)std::floor(p.x), (int)std::floor(p.y), Tile::Exit);
        m_exits.push_back(p);
    }
    if (m_exits.empty()) {
        Vec2 p = m_rooms.back().Center();
        p.x = std::floor(p.x) + 0.5f;
        p.y = std::floor(p.y) + 0.5f;
        SetTile((int)std::floor(p.x), (int)std::floor(p.y), Tile::Exit);
        m_exits.push_back(p);
    }

    // --- Room zone tags (PUBLIC / PATROL / RESTRICTED) ---
    m_zone.assign(m_mapW * m_mapH, static_cast<uint8_t>(ZoneTag::Public));
    for (auto& r : m_rooms) r.zone = ZoneTag::Public;
    const int restrictedChance = (m_floor >= 3) ? 26 : 18;
    const int patrolChance = 38;
    for (size_t i = 1; i < m_rooms.size(); ++i) {
        int roll = RandInt(m_rng, 0, 99);
        if (roll < restrictedChance) m_rooms[i].zone = ZoneTag::Restricted;
        else if (roll < restrictedChance + patrolChance) m_rooms[i].zone = ZoneTag::Patrol;
    }
    auto applyZones = [&]() {
        std::fill(m_zone.begin(), m_zone.end(), static_cast<uint8_t>(ZoneTag::Public));
        for (const auto& r : m_rooms) {
            for (int yy = r.y; yy < r.y + r.h; ++yy) {
                for (int xx = r.x; xx < r.x + r.w; ++xx) {
                    if (xx < 0 || yy < 0 || xx >= m_mapW || yy >= m_mapH) continue;
                    m_zone[TileIndex(xx, yy)] = static_cast<uint8_t>(r.zone);
                }
            }
        }
    };
    applyZones();

    auto roomIndexAt = [&](int tx, int ty) -> int {
        for (size_t i = 0; i < m_rooms.size(); ++i) {
            const auto& r = m_rooms[i];
            if (tx >= r.x && tx < r.x + r.w && ty >= r.y && ty < r.y + r.h) return static_cast<int>(i);
        }
        return -1;
    };

    // Guarantee at least one PUBLIC route from the spawn to an exit.
    std::vector<bool> onPublicRoute(m_rooms.size(), false);
    {
        static const int kDx[4] = { 1, -1, 0, 0 };
        static const int kDy[4] = { 0, 0, 1, -1 };
        int sx = static_cast<int>(std::floor(m_playerPos.x));
        int sy = static_cast<int>(std::floor(m_playerPos.y));
        const int start = TileIndex(sx, sy);
        std::vector<int> prev(m_mapW * m_mapH, -1);
        std::vector<int> queue;
        queue.reserve(256);
        prev[start] = start;
        queue.push_back(start);
        int found = -1;
        for (size_t head = 0; head < queue.size() && found < 0; ++head) {
            int cur = queue[head];
            int cx = cur % m_mapW;
            int cy = cur / m_mapW;
            if (GetTile(cx, cy) == Tile::Exit) { found = cur; break; }
            for (int k = 0; k < 4; ++k) {
                int nx = cx + kDx[k], ny = cy + kDy[k];
                if (nx < 0 || ny < 0 || nx >= m_mapW || ny >= m_mapH) continue;
                if (IsSolid(nx, ny)) continue;
                int ni = TileIndex(nx, ny);
                if (prev[ni] != -1) continue;
                prev[ni] = cur;
                queue.push_back(ni);
            }
        }
        if (found >= 0) {
            for (int cur = found; ; cur = prev[cur]) {
                int cx = cur % m_mapW;
                int cy = cur / m_mapW;
                int ri = roomIndexAt(cx, cy);
                if (ri >= 0) {
                    m_rooms[ri].zone = ZoneTag::Public;
                    onPublicRoute[ri] = true;
                }
                if (cur == start) break;
            }
            onPublicRoute[0] = true;
            applyZones();
        }
    }

    // Keep at least one RESTRICTED room off the public route so the guard
    // uniform always has a "foreign zone" to watch out for.
    {
        bool anyRestricted = false;
        for (const auto& r : m_rooms) {
            if (r.zone == ZoneTag::Restricted) { anyRestricted = true; break; }
        }
        if (!anyRestricted && m_rooms.size() >= 4) {
            std::vector<int> candidates;
            for (size_t i = 1; i < m_rooms.size(); ++i) {
                if (i < onPublicRoute.size() && onPublicRoute[i]) continue;
                candidates.push_back(static_cast<int>(i));
            }
            if (!candidates.empty()) {
                m_rooms[candidates[RandInt(m_rng, 0, static_cast<int>(candidates.size()) - 1)]].zone = ZoneTag::Restricted;
                applyZones();
            }
        }
    }

    // Objective selection by floor / biome.
    if (m_floor == 1) m_objective = Objective::Escape;
    else if (m_floor >= m_maxFloors) m_objective = Objective::StealRelic;
    else if (m_biome == 3) m_objective = (RandInt(m_rng, 0, 1) == 0) ? Objective::Ghost : Objective::StealRelic;
    else if (m_biome == 1) m_objective = (RandInt(m_rng, 0, 1) == 0) ? Objective::StealRelic : Objective::Escape;
    else {
        int r = RandInt(m_rng, 0, 2);
        m_objective = (r == 0) ? Objective::StealRelic : (r == 1 ? Objective::Rescue : Objective::Escape);
    }
    m_needKey = (m_floor >= m_maxFloors) || (m_biome == 1 && m_floor >= 4) ||
                (m_biome == 3 && RandInt(m_rng, 0, 1) == 0);
    m_hasKey = false;

    auto farFromExits = [&](const Vec2& p, float minD) {
        for (const auto& e : m_exits) if (Len2(e - p) < minD) return false;
        return true;
    };

    if (m_objective == Objective::StealRelic) {
        for (int attempt = 0; attempt < 80; ++attempt) {
            const MapRoom& r = m_rooms[RandInt(m_rng, 0, (int)m_rooms.size() - 1)];
            Vec2 p = roomSpot(r);
            if (Len2(p - m_playerPos) < 3.0f) continue;
            if (!farFromExits(p, 1.5f)) continue;
            m_relic.pos = p;
            m_relic.present = true;
            m_relic.taken = false;
            break;
        }
    }
    if (m_objective == Objective::Rescue) {
        for (int attempt = 0; attempt < 80; ++attempt) {
            const MapRoom& r = m_rooms[RandInt(m_rng, 0, (int)m_rooms.size() - 1)];
            Vec2 p = roomSpot(r);
            if (Len2(p - m_playerPos) < 3.0f) continue;
            if (!farFromExits(p, 1.5f)) continue;
            if (m_relic.present && Len2(p - m_relic.pos) < 1.5f) continue;
            m_npc.pos = p;
            m_npc.present = true;
            m_npc.freed = false;
            break;
        }
    }

    // Loot + medkits.
    m_loot.clear();
    m_medkits.clear();
    const auto& preset = game::Preset(m_difficulty);
    int lootCount = preset.lootCount + RandInt(m_rng, 0, 2) + (HasMutator(Mutator::Crowded) ? 2 : 0);
    for (int i = 0; i < lootCount; ++i) {
        for (int attempt = 0; attempt < 40; ++attempt) {
            int ri = RandInt(m_rng, 1, (int)m_rooms.size() - 1);
            Vec2 p = roomSpot(m_rooms[ri]);
            if (!farFromExits(p, 0.9f)) continue;
            if (m_relic.present && Len2(p - m_relic.pos) < 1.0f) continue;
            if (m_npc.present && Len2(p - m_npc.pos) < 1.0f) continue;
            if (Len2(p - m_playerPos) < 1.5f) continue;
            LootItem it;
            it.pos = p;
            it.big = (RandInt(m_rng, 0, 100) < 25);
            it.value = it.big ? rul::kBigGoldValue : rul::kGoldValue;
            it.taken = false;
            m_loot.push_back(it);
            break;
        }
    }
    for (int i = 0; i < preset.medkitCount; ++i) {
        for (int attempt = 0; attempt < 40; ++attempt) {
            int ri = RandInt(m_rng, 1, (int)m_rooms.size() - 1);
            Vec2 p = roomSpot(m_rooms[ri]);
            if (!farFromExits(p, 0.9f)) continue;
            if (m_relic.present && Len2(p - m_relic.pos) < 1.0f) continue;
            if (m_npc.present && Len2(p - m_npc.pos) < 1.0f) continue;
            Medkit m;
            m.pos = p;
            m.taken = false;
            m_medkits.push_back(m);
            break;
        }
    }

    // Guards.
    m_guards.clear();
    int guardCount = preset.guardCountBase + (m_floor - 1) * preset.guardCountPerFloor;
    if (HasMutator(Mutator::Crowded)) guardCount += 1;
    m_floorReinforcements = (std::min)(m_alarmStrikes / rul::kAlarmStrikesPerReinforcement, rul::kMaxFloorReinforcements);
    guardCount += m_floorReinforcements;
    guardCount = (std::min)(guardCount, 14);

    auto pickGuardPos = [&](int attempt) -> Vec2 {
        int ri = roomOrder[attempt % roomOrder.size()];
        Vec2 p = m_rooms[ri].Center();
        p.x = std::floor(p.x) + 0.5f;
        p.y = std::floor(p.y) + 0.5f;
        if (Len2(p - m_playerPos) < 5.0f) {
            Vec2 alt = m_rooms[roomOrder[0]].Center();
            alt.x = std::floor(alt.x) + 0.5f;
            alt.y = std::floor(alt.y) + 0.5f;
            if (Len2(alt - m_playerPos) >= 5.0f) p = alt;
        }
        return p;
    };

    if (m_floor >= m_maxFloors) {
        Vec2 wpos = pickGuardPos(0);
        AddGuard(GuardKind::Warden, wpos, m_needKey);
        for (int i = 1; i < guardCount; ++i) AddGuard(GuardKind::Guard, pickGuardPos(i), false);
    } else {
        std::vector<GuardKind> kinds;
        for (int i = 0; i < guardCount; ++i) {
            GuardKind k = GuardKind::Guard;
            if (bd.dogPercent > 0 && RandInt(m_rng, 0, 99) < bd.dogPercent) k = GuardKind::Dog;
            kinds.push_back(k);
        }
        if (!kinds.empty() && m_needKey) {
            int idx = RandInt(m_rng, 0, (int)kinds.size() - 1);
            kinds[idx] = GuardKind::Captain;
        }
        for (int i = 0; i < guardCount; ++i) {
            GuardKind k = kinds[i];
            Vec2 p = (k == GuardKind::Captain) ? pickGuardPos(0) : pickGuardPos(i);
            AddGuard(k, p, k == GuardKind::Captain);
        }
        for (int i = 0; i < bd.cameraCount; ++i) {
            for (int attempt = 0; attempt < 30; ++attempt) {
                int ri = RandInt(m_rng, 1, (int)m_rooms.size() - 1);
                Vec2 p = roomSpot(m_rooms[ri]);
                if (Len2(p - m_playerPos) < 5.0f) continue;
                if (!farFromExits(p, 1.0f)) continue;
                AddGuard(GuardKind::Camera, p, false);
                break;
            }
        }
    }

    // Guard uniform lockers: 1-2 per floor, leaning towards patrol/restricted rooms.
    {
        std::vector<int> preferredRooms;
        for (size_t i = 0; i < m_rooms.size(); ++i) {
            if (m_rooms[i].zone != ZoneTag::Public) preferredRooms.push_back(static_cast<int>(i));
        }
        int disguiseCount = RandInt(m_rng, rul::kDisguisePerFloorMin, rul::kDisguisePerFloorMax);
        for (int i = 0; i < disguiseCount; ++i) {
            for (int attempt = 0; attempt < 80; ++attempt) {
                int ri;
                if (!preferredRooms.empty() && RandInt(m_rng, 0, 99) < 65) {
                    ri = preferredRooms[RandInt(m_rng, 0, static_cast<int>(preferredRooms.size()) - 1)];
                } else {
                    ri = RandInt(m_rng, 0, static_cast<int>(m_rooms.size()) - 1);
                }
                Vec2 p = roomSpot(m_rooms[ri]);
                if (Len2(p - m_playerPos) < 3.0f) continue;
                if (!farFromExits(p, 0.9f)) continue;
                if (m_relic.present && Len2(p - m_relic.pos) < 1.0f) continue;
                if (m_npc.present && Len2(p - m_npc.pos) < 1.0f) continue;
                bool clash = false;
                for (const auto& l : m_loot) if (!l.taken && Len2(l.pos - p) < 1.0f) { clash = true; break; }
                if (!clash) for (const auto& mk : m_medkits) if (!mk.taken && Len2(mk.pos - p) < 1.0f) { clash = true; break; }
                if (!clash) for (const auto& g : m_guards) if (Len2(g.pos - p) < 1.2f) { clash = true; break; }
                if (!clash) for (const auto& d : m_disguises) if (Len2(d.pos - p) < 2.0f) { clash = true; break; }
                if (clash) continue;
                DisguisePickup dp;
                dp.pos = p;
                dp.kind = DisguiseKind::Guard;
                dp.taken = false;
                m_disguises.push_back(dp);
                break;
            }
        }
        if (m_disguises.empty()) {
            DisguisePickup dp;
            dp.pos = RandomFloorPosFar(3.0f, 1.0f);
            dp.kind = DisguiseKind::Guard;
            dp.taken = false;
            m_disguises.push_back(dp);
        }
    }

    m_stones = (int)rul::kBaseStones + (HasGadget(Gadget::StonePouch) ? 2 : 0);
}

void StealthGame::NewRun() {
    const auto& preset = game::Preset(m_difficulty);
    // Roll two distinct run mutators.
    m_mutatorMask = 0;
    int first = RandInt(m_rng, 0, (int)Mutator::Count - 1);
    int second = RandInt(m_rng, 0, (int)Mutator::Count - 1);
    for (int guard = 0; guard < 20 && second == first; ++guard) {
        second = RandInt(m_rng, 0, (int)Mutator::Count - 1);
    }
    m_mutatorMask |= (1u << first);
    m_mutatorMask |= (1u << second);

    m_maxHp = preset.playerHp;
    if (HasMutator(Mutator::Greed)) m_maxHp -= 1;
    if (HasGadget(Gadget::IronVest)) m_maxHp += 1;
    if (m_maxHp < 1) m_maxHp = 1;
    m_hp = m_maxHp;
    m_gold = 0;
    m_floor = 1;
    m_damageCooldown = 0.0f;
    m_alarmStrikes = 0;
    m_runBanked = false;
    m_lastBanked = 0;
    m_hintTimer = 0.0f;
    m_hintText.clear();
    m_floatTexts.clear();
    m_noiseRings.clear();
    m_stone = ThrownStone{};
    m_disguises.clear();
    m_disguiseOwned = DisguiseKind::None;
    m_disguiseActive = false;
    m_disguiseTimer = 0.0f;
    m_disguiseBreakTimer = 0.0f;
    m_disguiseNoticeCooldown = 0.0f;
    m_lastTickSecond = 0;
    m_disguiseToast.clear();
    m_disguiseToastTimer = 0.0f;
    m_runs += 1;
    RequestConfigSave();
    BuildFloor(m_floor);
}

void StealthGame::BuildFloor(int floor) {
    m_floor = floor;
    m_biome = game::BiomeIndexForFloor(m_floor);
    GenerateMap();
    m_floorIntroTimer = game::Timing::kFloorIntroSeconds;
    m_onExit = false;
    m_playerHidden = false;
    m_playerMoving = false;
    m_playerNoiseRadius = 0.0f;
    m_floatTexts.clear();
    m_hintTimer = 0.0f;
    m_noiseRings.clear();
    m_stone = ThrownStone{};
    m_alarmActive = false;
    m_alarmTimer = 0.0f;
    m_alarmCooldown = 0.0f;
    m_reinforceSpawned = 0;
    m_floorDetected = false;
    // A worn uniform is spent; a stowed one stays in the single slot.
    if (m_disguiseActive) m_disguiseOwned = DisguiseKind::None;
    m_disguiseActive = false;
    m_disguiseTimer = 0.0f;
    m_disguiseBreakTimer = 0.0f;
    m_disguiseNoticeCooldown = 0.0f;
    m_lastTickSecond = 0;
    m_disguiseToast.clear();
    m_disguiseToastTimer = 0.0f;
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

void StealthGame::SetHint(const std::string& text, float seconds) {
    m_hintText = text;
    m_hintTimer = seconds;
}

void StealthGame::EndRun() {
    if (m_runBanked) return;
    m_runBanked = true;
    m_lastBanked = m_gold / 3;
    m_metaGold += m_lastBanked;
    if (m_gold > m_highScore) m_highScore = m_gold;
    if (m_floor > m_bestFloor) m_bestFloor = m_floor;
    RequestConfigSave();
    SaveConfig();
}

void StealthGame::DamagePlayer(int amount) {
    if (m_damageCooldown > 0.0f) return;
    if (m_disguiseActive) BreakDisguise(txt::kDisguiseHurt);
    m_hp -= amount;
    m_damageCooldown = rul::kCatchCooldown;
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.8f, 0.6f, 0.25f);
    SpawnFloatText(m_playerPos, "-HP", col::kHudWarn);
    if (m_hp <= 0) {
        m_hp = 0;
        EndRun();
        m_screen = Screen::GameOver;
        m_endScreenTimer = game::Timing::kEndScreenLockoutSeconds;
        if (m_engine) StopVibration(m_engine->GetInput());
    }
}

void StealthGame::UpdateVisibility() {
    if (m_seen.size() != m_map.size()) m_seen.assign(m_map.size(), 0);
    if (m_exposed.size() != m_map.size()) m_exposed.assign(m_map.size(), 0);
    for (size_t i = 0; i < m_seen.size(); ++i) {
        if (m_seen[i] == 2) m_seen[i] = 1;
    }
    const float radius = 8.5f;
    const int rays = 120;
    for (int i = 0; i < rays; ++i) {
        float a = (6.2831853f * static_cast<float>(i)) / static_cast<float>(rays);
        float cs = std::cos(a);
        float sn = std::sin(a);
        for (float t = 0.0f; t <= radius; t += 0.3f) {
            int tx = static_cast<int>(std::floor(m_playerPos.x + cs * t));
            int ty = static_cast<int>(std::floor(m_playerPos.y + sn * t));
            if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) break;
            m_seen[TileIndex(tx, ty)] = 2;
            if (IsSolid(tx, ty)) break;
        }
    }
    int px = static_cast<int>(std::floor(m_playerPos.x));
    int py = static_cast<int>(std::floor(m_playerPos.y));
    if (px >= 0 && py >= 0 && px < m_mapW && py < m_mapH) m_seen[TileIndex(px, py)] = 2;

    // Tile highlight: which visible tiles are covered by a guard's line of sight?
    std::fill(m_exposed.begin(), m_exposed.end(), 0);
    for (const auto& g : m_guards) {
        const bool fooled = DisguiseFools(g);
        float viewDist = GuardViewDist(g);
        if (fooled) viewDist = (std::min)(viewDist, rul::kDisguiseCloseRange);
        float cosHalf = std::cos(GuardViewHalfAngle(g));
        Vec2 gf = Norm2(g.facing);
        int minX = (std::max)(0, (int)std::floor(g.pos.x - viewDist));
        int maxX = (std::min)(m_mapW - 1, (int)std::floor(g.pos.x + viewDist));
        int minY = (std::max)(0, (int)std::floor(g.pos.y - viewDist));
        int maxY = (std::min)(m_mapH - 1, (int)std::floor(g.pos.y + viewDist));
        for (int ty = minY; ty <= maxY; ++ty) {
            for (int tx = minX; tx <= maxX; ++tx) {
                int idx = TileIndex(tx, ty);
                if (m_seen[idx] != 2) continue;
                Vec2 tc = TileCenter(tx, ty);
                Vec2 d = tc - g.pos;
                float dist = Len2(d);
                if (fooled) {
                    // Fooled guards only threaten the 1.5-tile close range (360 degrees).
                    if (dist > viewDist) continue;
                    if (!HasLineOfSight(g.pos, tc)) continue;
                    m_exposed[idx] = 1;
                    continue;
                }
                bool smellHit = (g.kind == GuardKind::Dog && dist < rul::kDogSmellRadius);
                if (!smellHit) {
                    if (dist > viewDist) continue;
                    bool inCone = dist < 0.0001f;
                    if (!inCone && Dot2(gf, Norm2(d)) >= cosHalf) inCone = true;
                    if (!inCone) continue;
                    if (!HasLineOfSight(g.pos, tc)) continue;
                }
                m_exposed[idx] = 1;
            }
        }
    }
}

void StealthGame::UpdatePlayer(float dt, Input& input) {
    Vec2 move{ 0.0f, 0.0f };
    if (input.IsActionDown(game::Aid(GameAction::MoveLeft)))  move.x -= 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveRight))) move.x += 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveUp)))    move.y -= 1.0f;
    if (input.IsActionDown(game::Aid(GameAction::MoveDown)))  move.y += 1.0f;

    float mag = Len2(move);
    if (mag > 1.0f) { move.x /= mag; move.y /= mag; }

    m_sneaking = input.IsActionDown(game::Aid(GameAction::Sneak));
    float speed = rul::kPlayerSpeed * (m_sneaking ? rul::kSneakMul : 1.0f);

    const Vec2 before = m_playerPos;
    if (mag > 0.001f) {
        Vec2 dir = Norm2(move);
        m_playerFacing = dir;
        m_playerAngle = std::atan2(dir.y, dir.x);
        Vec2 step = { dir.x * speed * dt, dir.y * speed * dt };
        float nx = m_playerPos.x + step.x;
        float ny = m_playerPos.y + step.y;
        if (CanWalk(nx, m_playerPos.y, rul::kPlayerRadius)) m_playerPos.x = nx;
        if (CanWalk(m_playerPos.x, ny, rul::kPlayerRadius)) m_playerPos.y = ny;
    }
    m_playerMoving = Len2(m_playerPos - before) > 0.0001f;

    // Movement noise radius (running is loud, sneaking is quiet).
    float noise = 0.0f;
    if (m_playerMoving) {
        if (m_sneaking) noise = rul::kNoiseSneak * (HasGadget(Gadget::SilentBoots) ? 0.5f : 1.0f);
        else noise = rul::kNoiseRun;
        if (HasMutator(Mutator::Quiet)) noise *= 0.7f;
    }
    m_playerNoiseRadius = noise;

    int tx = static_cast<int>(std::floor(m_playerPos.x));
    int ty = static_cast<int>(std::floor(m_playerPos.y));
    Tile t = GetTile(tx, ty);
    float vis = TileVisibility(tx, ty);
    if (m_sneaking) vis *= rul::kSneakVisibilityMul;
    m_playerHidden = (vis < 0.6f);
    m_onExit = (t == Tile::Exit);

    // Throw a stone (noise decoy).
    if (input.ActionPressed(game::Aid(GameAction::Throw))) {
        if (m_stones > 0 && !m_stone.active) {
            if (m_disguiseActive) BreakDisguise(txt::kDisguiseAttack);
            m_stones--;
            Vec2 dir = Norm2(m_playerFacing);
            if (dir.x == 0.0f && dir.y == 0.0f) dir = { 0.0f, -1.0f };
            Vec2 landing = m_playerPos;
            for (float tt = 0.25f; tt <= rul::kThrowRange; tt += 0.2f) {
                Vec2 p = m_playerPos + dir * tt;
                if (IsSolid((int)std::floor(p.x), (int)std::floor(p.y))) break;
                landing = p;
            }
            m_stone.active = true;
            m_stone.from = m_playerPos;
            m_stone.to = landing;
            m_stone.pos = m_playerPos;
            m_stone.t = 0.0f;
        } else if (m_stones <= 0) {
            SetHint(txt::kNoStonesHint);
        }
    }

    // Interact: exits, rescuing the prisoner, pickpocketing the key carrier.
    if (input.ActionPressed(game::Aid(GameAction::Interact))) {
        if (m_onExit) {
            TryDescend();
        } else {
            bool handled = false;
            if (m_objective == Objective::Rescue && m_npc.present && !m_npc.freed &&
                Len2(m_playerPos - m_npc.pos) < rul::kNpcInteractRange) {
                m_npc.freed = true;
                m_gold += rul::kRescueBonus;
                SpawnFloatText(m_npc.pos, "FREED!", col::kNpcBody);
                if (m_engine) PulseVibration(m_engine->GetInput(), 0.2f, 0.4f, 0.12f);
                handled = true;
            }
            for (auto& g : m_guards) {
                if (handled) break;
                if (!g.hasKey) continue;
                float d = Len2(m_playerPos - g.pos);
                if (d > rul::kPickpocketRange) continue;
                if (!m_sneaking) { SetHint(txt::kStealKeyHint); break; }
                Vec2 toP = Norm2(m_playerPos - g.pos);
                float behind = Dot2(Norm2(g.facing), toP);
                if (g.kind != GuardKind::Camera && behind < -0.1f &&
                    g.state != GuardState::Alert && g.state != GuardState::Searching) {
                    g.hasKey = false;
                    m_hasKey = true;
                    SpawnFloatText(m_playerPos, "KEY STOLEN!", col::kKey);
                    if (m_engine) PulseVibration(m_engine->GetInput(), 0.2f, 0.4f, 0.12f);
                    handled = true;
                } else if (g.kind != GuardKind::Camera) {
                    SetHint(txt::kKeyHint);
                    break;
                }
            }
            // Guard uniform lockers: one-slot pickup.
            if (!handled) {
                for (auto& dp : m_disguises) {
                    if (dp.taken) continue;
                    if (Len2(m_playerPos - dp.pos) > rul::kDisguisePickupRange) continue;
                    if (m_disguiseOwned != DisguiseKind::None || m_disguiseActive) {
                        SetHint(txt::kDisguiseSlotFull);
                    } else {
                        dp.taken = true;
                        m_disguiseOwned = dp.kind;
                        SpawnFloatText(dp.pos, txt::kDisguiseTaken, col::kDisguise);
                        SetHint(txt::kDisguiseReadyHint, 2.8f);
                        if (m_engine) PulseVibration(m_engine->GetInput(), 0.2f, 0.4f, 0.12f);
                    }
                    handled = true;
                    break;
                }
            }
        }
    }

    // Wear / use the single disguise slot.
    if (input.ActionPressed(game::Aid(GameAction::Disguise))) {
        if (m_disguiseActive) {
            SetHint(txt::kDisguiseAlreadyOn);
        } else if (m_disguiseOwned == DisguiseKind::None) {
            SetHint(txt::kDisguiseNoSlot);
        } else {
            ActivateDisguise();
        }
    }
}

void StealthGame::TryDescend() {
    if (m_needKey && !m_hasKey) {
        SetHint(txt::kLockedHint);
        SpawnFloatText(m_playerPos, "LOCKED", col::kLockedExit);
        return;
    }
    if (m_objective == Objective::StealRelic && !m_relic.taken) {
        SetHint(txt::kRelicHint);
        SpawnFloatText(m_playerPos, "RELIC!", col::kRelic);
        return;
    }
    if (m_objective == Objective::Rescue && !m_npc.freed) {
        SetHint(txt::kNpcHint);
        return;
    }
    bool objectiveOk = !(m_objective == Objective::Ghost && m_floorDetected);
    if (objectiveOk) m_gold += rul::kObjectiveBonus;
    if (m_floor >= m_maxFloors) {
        m_gold += rul::kAllClearBonus;
        EndRun();
        m_screen = Screen::Victory;
        m_endScreenTimer = game::Timing::kEndScreenLockoutSeconds;
        if (m_engine) StopVibration(m_engine->GetInput());
        return;
    }
    m_gold += rul::kExitBonusPerFloor;
    BuildFloor(m_floor + 1);
    if (m_engine) PulseVibration(m_engine->GetInput(), 0.2f, 0.4f, 0.12f);
}

const char* StealthGame::ObjectiveTitle() const {
    switch (m_objective) {
    case Objective::StealRelic: return txt::kObjRelic;
    case Objective::Ghost: return txt::kObjGhost;
    case Objective::Rescue: return txt::kObjRescue;
    default: return txt::kObjEscape;
    }
}

// A discrete noise event (thrown stone / clatter): lures guards to investigate.
void StealthGame::EmitNoise(const Vec2& pos, float radius, float suspicion, float searchTime, bool visual) {
    if (visual) {
        NoiseRing r;
        r.pos = pos;
        r.radius = 0.2f;
        r.maxRadius = radius;
        r.life = 0.6f;
        r.maxLife = 0.6f;
        r.color = col::kStone;
        m_noiseRings.push_back(r);
    }
    for (auto& g : m_guards) {
        if (g.kind == GuardKind::Camera) continue;
        if (g.state == GuardState::Alert) continue;
        float hearMul = (g.kind == GuardKind::Dog) ? rul::kDogHearingMul : (g.kind == GuardKind::Warden ? 1.5f : 1.0f);
        if (HasMutator(Mutator::SharpEars)) hearMul *= 1.6f;
        float hRadius = radius * hearMul;
        float d = Len2(g.pos - pos);
        if (d > hRadius) continue;
        float f = 1.0f - d / hRadius;
        if (!HasLineOfSight(g.pos, pos)) f *= 0.75f;
        g.lastKnownPos = pos;
        float target = suspicion * (0.65f + 0.35f * f);
        if (g.suspicion < target) g.suspicion = target;
        if (g.suspicion >= rul::kSuspicionSearchThreshold) {
            if (g.state == GuardState::Patrol || g.state == GuardState::Suspicious || g.state == GuardState::Searching) {
                g.state = GuardState::Searching;
            }
            g.searchTimer = (std::max)(g.searchTimer, searchTime);
            g.lookAngle = std::atan2(pos.y - g.pos.y, pos.x - g.pos.x);
        } else if (g.state == GuardState::Patrol) {
            g.state = GuardState::Suspicious;
        }
        g.repathTimer = 0.0f;
    }
}

void StealthGame::UpdateAlarm(float dt) {
    if (!m_alarmActive) return;
    m_alarmTimer -= dt;
    if (m_alarmTimer > 0.0f) return;
    int spawn = 1 + (m_floor >= 5 ? 1 : 0);
    if (m_reinforceSpawned < 4) {
        for (int i = 0; i < spawn && m_reinforceSpawned < 4; ++i) {
            Vec2 p = RandomFloorPosFar(6.0f, 1.5f);
            AddGuard(GuardKind::Guard, p, false);
            m_reinforceSpawned++;
        }
        SpawnFloatText(m_playerPos, "REINFORCEMENTS!", col::kGuardAlert);
        if (m_engine) PulseVibration(m_engine->GetInput(), 0.5f, 0.5f, 0.25f);
    }
    bool anyActive = false;
    for (const auto& g : m_guards) {
        if (g.state == GuardState::Alert || g.state == GuardState::Searching) { anyActive = true; break; }
    }
    m_alarmActive = anyActive;
    m_alarmTimer = rul::kAlarmDuration;
}

void StealthGame::UpdateGuards(float dt) {
    const auto& preset = game::Preset(m_difficulty);
    const float catchDist = rul::kCatchDistance;
    float suspicionBuildMul = rul::kSuspicionBuildMul * (HasMutator(Mutator::IronNerves) ? 0.75f : 1.0f);
    // Foreign zone: a guard uniform is out of place in a restricted room,
    // so suspicion builds faster even during the short grace buffer.
    if (m_disguiseActive && ZoneAt(m_playerPos) == ZoneTag::Restricted) {
        suspicionBuildMul *= rul::kDisguiseForeignBuildMul;
    }
    const float guardSpeedMul = HasMutator(Mutator::Hunters) ? 1.15f : 1.0f;

    std::vector<Vec2> alertShouts;
    bool disguiseBlown = false;

    for (auto& g : m_guards) {
        if (g.alertFlash > 0.0f) g.alertFlash -= dt;

        GuardState prevState = g.state;
        const bool fooledNow = DisguiseFools(g);
        float detection = GuardDetection(g);
        bool canSee = detection > 0.0f;
        g.seesPlayer = canSee;

        if (canSee) {
            g.timeSinceSeen = 0.0f;
            g.lastKnownPos = m_playerPos;
            g.suspicion += dt * suspicionBuildMul * detection * (1.0f / (std::max)(0.1f, preset.suspicionTime));
            if (g.suspicion > 1.0f) g.suspicion = 1.0f;
            if (g.state == GuardState::Searching) g.searchTimer = rul::kSearchTime;
            if (g.state == GuardState::Alert) g.searchTimer = rul::kAlertSearchTime;
        } else {
            g.timeSinceSeen += dt;
        }

        // Continuous hearing of footsteps / movement noise.
        bool heardPlayer = false;
        if (g.kind != GuardKind::Camera && g.state != GuardState::Alert && m_playerNoiseRadius > 0.01f) {
            float hearMul = 1.0f;
            if (g.kind == GuardKind::Dog) hearMul = rul::kDogHearingMul;
            else if (g.kind == GuardKind::Warden) hearMul = 1.5f;
            if (HasMutator(Mutator::SharpEars)) hearMul *= 1.6f;
            float hearRadius = m_playerNoiseRadius * hearMul;
            float distP = Len2(m_playerPos - g.pos);
            if (distP < hearRadius) {
                float factor = 1.0f - distP / hearRadius;
                if (!HasLineOfSight(g.pos, m_playerPos)) factor *= 0.7f;
                if (factor > 0.05f) {
                    heardPlayer = true;
                    g.lastKnownPos = m_playerPos;
                    float targetSus = (std::min)(0.60f, factor * 0.72f);
                    if (g.suspicion < targetSus) g.suspicion = targetSus;
                    if (g.state == GuardState::Patrol) {
                        if (g.suspicion >= rul::kSuspicionSearchThreshold) {
                            g.state = GuardState::Searching;
                            g.searchTimer = rul::kSearchTime;
                            g.lookAngle = std::atan2(m_playerPos.y - g.pos.y, m_playerPos.x - g.pos.x);
                        } else if (g.suspicion >= rul::kSuspicionNoticeThreshold) {
                            g.state = GuardState::Suspicious;
                        }
                    } else if (g.state == GuardState::Suspicious) {
                        if (g.suspicion >= rul::kSuspicionSearchThreshold) {
                            g.state = GuardState::Searching;
                            g.searchTimer = rul::kSearchTime;
                        }
                    } else if (g.state == GuardState::Searching) {
                        g.searchTimer = (std::max)(g.searchTimer, rul::kSearchTime * 0.8f);
                    }
                }
            }
        }

        if (g.suspicion >= 1.0f) g.suspicion = 1.0f;

        // Upward state transitions from the perception meter.
        if (canSee && g.suspicion >= 1.0f) {
            // Being unmasked at close range is worse than a normal detection:
            // the uniform is spent and the alarm is escalated.
            if (fooledNow && !disguiseBlown) {
                disguiseBlown = true;
                if (g.state == GuardState::Alert) alertShouts.push_back(g.pos);
                BreakDisguise(txt::kDisguiseBlown);
            }
            g.state = GuardState::Alert;
            g.searchTimer = rul::kAlertSearchTime;
        } else if (g.suspicion >= rul::kSuspicionSearchThreshold) {
            if (g.state == GuardState::Patrol || g.state == GuardState::Suspicious) {
                g.state = GuardState::Searching;
                g.searchTimer = (std::max)(g.searchTimer, rul::kSearchTime);
                g.lookAngle = std::atan2(g.lastKnownPos.y - g.pos.y, g.lastKnownPos.x - g.pos.x);
            }
        } else if (g.suspicion >= rul::kSuspicionNoticeThreshold) {
            if (g.state == GuardState::Patrol) g.state = GuardState::Suspicious;
        }

        if (!canSee) {
            if (g.state == GuardState::Alert) {
                g.searchTimer -= dt;
                if (g.searchTimer <= 0.0f) {
                    // Lost the trail: actively search the last known position.
                    g.state = GuardState::Searching;
                    g.searchTimer = rul::kSearchTime;
                    if (g.suspicion > 0.62f) g.suspicion = 0.62f;
                    g.lookAngle = std::atan2(g.facing.y, g.facing.x);
                }
            } else if (g.state == GuardState::Searching) {
                if (!heardPlayer) g.searchTimer -= dt;
                if (g.searchTimer <= 0.0f) {
                    if (g.kind == GuardKind::Camera) {
                        g.state = GuardState::Patrol;
                    } else {
                        g.state = GuardState::Suspicious;
                    }
                    if (g.suspicion > 0.35f) g.suspicion = 0.35f;
                }
            } else if (g.state == GuardState::Suspicious || g.state == GuardState::Patrol) {
                g.suspicion -= dt * rul::kAlertDecayRate;
                if (g.suspicion <= 0.0f) {
                    g.suspicion = 0.0f;
                    g.state = GuardState::Patrol;
                }
            }
        } else if (g.state == GuardState::Patrol && g.suspicion >= rul::kSuspicionNoticeThreshold) {
            g.state = GuardState::Suspicious;
        }

        if (g.state == GuardState::Alert && prevState != GuardState::Alert) {
            g.alertFlash = 0.45f;
            alertShouts.push_back(g.pos);
        }

        // Movement / behaviour per state and kind.
        if (g.kind == GuardKind::Camera) {
            g.lookAngle += dt * rul::kCameraSpinSpeed * g.spinDir;
            g.facing = { std::cos(g.lookAngle), std::sin(g.lookAngle) };
        } else {
            float speed = preset.guardSpeed * guardSpeedMul;
            if (g.kind == GuardKind::Dog) speed *= rul::kDogSpeedMul;
            else if (g.kind == GuardKind::Captain) speed *= 1.05f;
            else if (g.kind == GuardKind::Warden) speed *= rul::kWardenSpeedMul;

            if (g.state == GuardState::Alert) {
                speed *= preset.alertSpeedMul;
                bool arrived = MoveGuardTowards(g, g.lastKnownPos, speed, dt, true);
                if (arrived && !canSee) {
                    g.lookAngle += dt * 2.2f * g.spinDir;
                    g.facing = { std::cos(g.lookAngle), std::sin(g.lookAngle) };
                }
            } else if (g.state == GuardState::Searching) {
                speed *= 0.95f;
                bool arrived = MoveGuardTowards(g, g.lastKnownPos, speed, dt, false);
                if (arrived) {
                    g.lookAngle += dt * 2.5f * g.spinDir;
                    g.facing = { std::cos(g.lookAngle), std::sin(g.lookAngle) };
                }
            } else if (g.state == GuardState::Suspicious) {
                float dLast = Len2(g.lastKnownPos - g.pos);
                if (dLast > 0.6f) {
                    speed *= 0.4f;
                    MoveGuardTowards(g, g.lastKnownPos, speed, dt, true);
                } else {
                    Vec2 toLast = Norm2(g.lastKnownPos - g.pos);
                    float ll = Len2(g.lastKnownPos - g.pos);
                    if (ll > 0.001f) {
                        float k = (std::min)(1.0f, dt * 8.0f);
                        g.facing = Norm2(Vec2{ g.facing.x + (toLast.x - g.facing.x) * k,
                                               g.facing.y + (toLast.y - g.facing.y) * k });
                    }
                }
            } else {
                if (g.patrol.empty()) g.patrol.push_back(g.pos);
                Vec2 target = g.patrol[g.waypoint % g.patrol.size()];
                if (Len2(target - g.pos) < 0.35f) {
                    g.waypoint = (g.waypoint + 1) % static_cast<int>(g.patrol.size());
                    target = g.patrol[g.waypoint];
                }
                MoveGuardTowards(g, target, speed, dt, false);
            }
        }

        // Catch player (melee types only; cameras just raise the alarm).
        if (g.kind != GuardKind::Camera) {
            Vec2 toP = m_playerPos - g.pos;
            if (Len2(toP) < catchDist && (canSee || g.state == GuardState::Alert)) {
                const bool unmaskedCatch = DisguiseFools(g);
                if (unmaskedCatch) {
                    disguiseBlown = true;
                    BreakDisguise(txt::kDisguiseBlown);
                }
                DamagePlayer(rul::kCatchDamage);
                const Vec2 kb = g.pos - Norm2(toP) * 0.8f;
                if (CanWalk(kb.x, kb.y, rul::kGuardRadius)) g.pos = kb;
                g.lastKnownPos = m_playerPos;
                if (g.state != GuardState::Alert) {
                    g.suspicion = 1.0f;
                    g.state = GuardState::Alert;
                    g.searchTimer = rul::kAlertSearchTime;
                    g.alertFlash = 0.45f;
                    alertShouts.push_back(g.pos);
                } else if (unmaskedCatch) {
                    alertShouts.push_back(g.pos);
                }
                if (m_screen != Screen::Playing) return;
            }
        }
    }

    // Alarm handling and shouting to nearby guards.
    if (!alertShouts.empty()) {
        const bool wasAlarmActive = m_alarmActive;
        if (!m_alarmActive) {
            m_alarmActive = true;
            m_alarmTimer = disguiseBlown ? rul::kDisguiseBlownAlarmTime : rul::kAlarmDuration;
        } else if (disguiseBlown) {
            // Being unmasked shortens the fuse even if an alarm is already running.
            m_alarmTimer = (std::min)(m_alarmTimer, rul::kDisguiseBlownAlarmTime);
        }
        if (disguiseBlown) {
            m_alarmStrikes += rul::kDisguiseBlownStrikes;
            m_alarmCooldown = 3.0f;
            SetHint(txt::kDisguiseBlownHint, 3.0f);
        } else if (m_alarmCooldown <= 0.0f) {
            m_alarmStrikes += 1;
            m_alarmCooldown = 3.0f;
        }
        m_floorDetected = true;
        if ((!wasAlarmActive || disguiseBlown) && m_engine) {
            PulseVibration(m_engine->GetInput(), 0.5f, 0.3f, 0.15f);
        }
        const float shoutRadius = rul::kPropagateAlertRadius * (disguiseBlown ? rul::kDisguiseBlownPropagateMul : 1.0f);
        for (const Vec2& shoutPos : alertShouts) {
            for (auto& other : m_guards) {
                if (other.state == GuardState::Alert) continue;
                if (other.kind == GuardKind::Camera) continue;
                if (Len2(other.pos - shoutPos) > shoutRadius) continue;
                other.lastKnownPos = m_playerPos;
                if (other.suspicion < rul::kNoiseSuspicion) other.suspicion = rul::kNoiseSuspicion;
                if (other.state == GuardState::Patrol || other.state == GuardState::Suspicious) {
                    other.state = GuardState::Searching;
                    other.searchTimer = (std::max)(other.searchTimer, rul::kSearchTime);
                }
                other.repathTimer = 0.0f;
            }
        }
    }
}

void StealthGame::CheckPickups(Input& /*input*/) {
    float goldMul = 1.0f;
    if (HasMutator(Mutator::Greed)) goldMul *= 2.0f;
    if (HasGadget(Gadget::GoldenTouch)) goldMul *= 1.25f;
    for (auto& it : m_loot) {
        if (it.taken) continue;
        if (Len2(m_playerPos - it.pos) < rul::kPickupRadius) {
            it.taken = true;
            int gain = (int)std::lround(it.value * goldMul);
            m_gold += gain;
            char buf[32];
            std::snprintf(buf, sizeof(buf), "+%d", gain);
            SpawnFloatText(it.pos, buf, col::kGold);
            if (m_engine) PulseVibration(m_engine->GetInput(), 0.1f, 0.3f, 0.08f);
        }
    }
    if (m_relic.present && !m_relic.taken && Len2(m_playerPos - m_relic.pos) < rul::kPickupRadius + 0.1f) {
        m_relic.taken = true;
        SpawnFloatText(m_relic.pos, "RELIC TAKEN!", col::kRelic);
        if (m_engine) PulseVibration(m_engine->GetInput(), 0.3f, 0.5f, 0.15f);
    }
    for (auto& m : m_medkits) {
        if (m.taken) continue;
        if (Len2(m_playerPos - m.pos) < rul::kPickupRadius) {
            if (m_hp < m_maxHp) {
                m.taken = true;
                m_hp = (std::min)(m_maxHp, m_hp + rul::kHealAmount);
                SpawnFloatText(m.pos, "+HP", col::kMedkit);
                if (m_engine) PulseVibration(m_engine->GetInput(), 0.0f, 0.4f, 0.10f);
            }
        }
    }
}

void StealthGame::UpdatePlaying(float dt, Input& input) {
    if (m_floorIntroTimer > 0.0f) m_floorIntroTimer -= dt;
    if (m_damageCooldown > 0.0f) m_damageCooldown -= dt;
    if (m_hintTimer > 0.0f) m_hintTimer -= dt;
    if (m_alarmCooldown > 0.0f) m_alarmCooldown -= dt;
    if (m_disguiseToastTimer > 0.0f) m_disguiseToastTimer -= dt;

    const int floorBefore = m_floor;
    UpdatePlayer(dt, input);
    if (m_screen != Screen::Playing || m_floor != floorBefore) return;
    UpdateDisguise(dt);
    if (m_floor != floorBefore) return;

    // Thrown stone flight + landing noise.
    if (m_stone.active) {
        m_stone.t += dt / rul::kStoneTravelTime;
        if (m_stone.t >= 1.0f) {
            m_stone.t = 1.0f;
            m_stone.pos = m_stone.to;
            m_stone.active = false;
            SpawnFloatText(m_stone.to, "CLATTER!", col::kStone);
            EmitNoise(m_stone.to, rul::kStoneNoiseRadius, rul::kStoneSuspicion, rul::kNoiseSearchTime, true);
        } else {
            m_stone.pos = m_stone.from + (m_stone.to - m_stone.from) * m_stone.t;
        }
    }

    UpdateGuards(dt);
    if (m_screen != Screen::Playing) return;
    UpdateAlarm(dt);
    if (m_screen != Screen::Playing) return;
    CheckPickups(input);
    UpdateVisibility();

    for (auto& r : m_noiseRings) {
        r.life -= dt;
        float k = 1.0f - (std::max)(0.0f, r.life) / r.maxLife;
        r.radius = 0.2f + (r.maxRadius - 0.2f) * k;
    }
    m_noiseRings.erase(std::remove_if(m_noiseRings.begin(), m_noiseRings.end(),
        [](const NoiseRing& r) { return r.life <= 0.0f; }), m_noiseRings.end());

    for (auto& ft : m_floatTexts) {
        ft.life -= dt;
        ft.pos.y -= dt * 0.4f;
    }
    m_floatTexts.erase(std::remove_if(m_floatTexts.begin(), m_floatTexts.end(),
        [](const FloatText& f) { return f.life <= 0.0f; }), m_floatTexts.end());
}


