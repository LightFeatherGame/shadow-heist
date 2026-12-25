#include "stealth_game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace lightfeather;
namespace rul = game::Rules;
namespace col = game::Colors;

static float Len2(Vec2 v) { return std::sqrt(v.x*v.x + v.y*v.y); }
static Vec2 Norm2(Vec2 v) { float l = Len2(v); return l > 0.0001f ? Vec2{v.x/l, v.y/l} : Vec2{0,0}; }
static float Dot2(Vec2 a, Vec2 b) { return a.x*b.x + a.y*b.y; }

Vec2 StealthGame::WorldToScreen(const Vec2& world, float ox, float oy, float ts) const {
    return { ox + world.x * ts, oy + world.y * ts };
}

void StealthGame::RenderWorld(Renderer& renderer) {
    // Compute map area (leave room for HUD)
    const float hudH = game::Layout::kHudHeight;
    const float availW = static_cast<float>(m_width);
    const float availH = static_cast<float>(m_height) - hudH;
    float ts = std::floor((std::min)(availW / static_cast<float>(m_mapW), availH / static_cast<float>(m_mapH)));
    if (ts < 8.0f) ts = 8.0f;
    const float mapPxW = ts * m_mapW;
    const float mapPxH = ts * m_mapH;
    const float ox = std::floor((availW - mapPxW) * 0.5f);
    const float oy = std::floor(hudH + (availH - mapPxH) * 0.5f);

    // Background
    renderer.DrawRect(0.0f, hudH, availW, availH, col::kBg);

    RenderMap(renderer, ox, oy, ts);
    RenderVisionCones(renderer, ox, oy, ts);
    RenderEntities(renderer, ox, oy, ts);

    // Floor intro banner
    if (m_floorIntroTimer > 0.0f) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), game::Text::kFloorIntro, m_floor, m_maxFloors);
        const float alpha = Clamp(m_floorIntroTimer / 0.4f, 0.0f, 1.0f);
        Color c = col::kTitle; c.a = alpha;
        DrawGlowText(renderer, buf, m_width * 0.5f, hudH + availH * 0.45f, 6.0f, c);
    }

    // Interaction hint
    if (m_onExit) {
        const char* msg = (m_floor >= m_maxFloors) ? "PRESS E TO ESCAPE" : "PRESS E TO DESCEND";
        DrawTextAt(renderer, msg, m_width * 0.5f - 90.0f, oy + mapPxH - 28.0f, 16, col::kExit);
    }
}

void StealthGame::RenderMap(Renderer& renderer, float ox, float oy, float ts) {
    for (int y = 0; y < m_mapH; ++y) {
        for (int x = 0; x < m_mapW; ++x) {
            const uint8_t vis = m_seen[TileIndex(x, y)];
            if (vis == 0) continue; // never seen
            const Tile t = m_map[TileIndex(x, y)];
            const float px = ox + x * ts;
            const float py = oy + y * ts;

            if (t == Tile::Wall) {
                renderer.DrawRect(px, py, ts, ts, col::kWall);
                renderer.DrawRect(px + 1, py + 1, ts - 2, (std::max)(1.0f, ts * 0.18f), col::kWallTop);
            } else if (t == Tile::Exit) {
                Color base = ((x + y) % 2 == 0) ? col::kFloor : col::kFloorAlt;
                renderer.DrawRect(px, py, ts, ts, base);
                renderer.DrawRectCentered(px + ts * 0.5f, py + ts * 0.5f, ts * 1.6f, ts * 1.6f, col::kExitGlow);
                renderer.DrawRectCentered(px + ts * 0.5f, py + ts * 0.5f, ts * 0.7f, ts * 0.7f, col::kExit);
            } else {
                Color c = ((x + y) % 2 == 0) ? col::kFloor : col::kFloorAlt;
                if (t == Tile::Shadow) c = ((x + y) % 2 == 0) ? col::kShadowFloor : col::kShadowAlt;
                if (t == Tile::Door) c = col::kDoor;
                renderer.DrawRect(px, py, ts, ts, c);
                if (t == Tile::Shadow) {
                    renderer.DrawRect(px + 1, py + 1, ts - 2, ts - 2, Color{0,0,0,0.15f});
                }
            }
            if (vis == 1) {
                renderer.DrawRect(px, py, ts, ts, col::kFogSeen);
            }
        }
    }
}

void StealthGame::RenderVisionCones(Renderer& renderer, float ox, float oy, float ts) {
    if (!m_showFov) return;
    const auto& preset = game::Preset(m_difficulty);
    const float viewDist = preset.viewDistance;
    const float halfAngle = preset.viewAngleDeg * 3.14159265f / 180.0f;

    for (const auto& g : m_guards) {
        // only draw if guard's tile is visible/seen
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] == 0) continue;

        Color cone = col::kVision;
        if (g.state == GuardState::Alert) cone = col::kVisionAlert;
        else if (g.state == GuardState::Suspicious) cone = col::kVisionSus;

        float baseAng = std::atan2(g.facing.y, g.facing.x);
        // draw cone as rays of small quads
        const int rays = 18;
        for (int i = 0; i <= rays; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(rays);
            float ang = baseAng - halfAngle + t * (2.0f * halfAngle);
            float cs = std::cos(ang);
            float sn = std::sin(ang);
            for (float d = 0.4f; d < viewDist; d += 0.45f) {
                float wx = g.pos.x + cs * d;
                float wy = g.pos.y + sn * d;
                int tx = static_cast<int>(std::floor(wx));
                int ty = static_cast<int>(std::floor(wy));
                if (IsSolid(tx, ty)) break;
                // only paint visible area
                if (tx >= 0 && ty >= 0 && tx < m_mapW && ty < m_mapH && m_seen[TileIndex(tx, ty)] == 0) continue;
                Vec2 sp = WorldToScreen({wx, wy}, ox, oy, ts);
                float s = (std::max)(2.0f, ts * 0.35f);
                renderer.DrawRectCentered(sp.x, sp.y, s, s, cone);
            }
        }
    }
}

void StealthGame::RenderEntities(Renderer& renderer, float ox, float oy, float ts) {
    // loot
    for (const auto& it : m_loot) {
        if (it.taken) continue;
        int tx = static_cast<int>(std::floor(it.pos.x));
        int ty = static_cast<int>(std::floor(it.pos.y));
        if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) continue;
        if (m_seen[TileIndex(tx, ty)] == 0) continue;
        Vec2 sp = WorldToScreen(it.pos, ox, oy, ts);
        float s = ts * (it.big ? 0.42f : 0.32f);
        renderer.DrawRectCentered(sp.x, sp.y, s * 1.6f, s * 1.6f, Color{col::kGold.r, col::kGold.g, col::kGold.b, 0.15f});
        renderer.DrawRectCentered(sp.x, sp.y, s, s, col::kGold);
        renderer.DrawRectCentered(sp.x, sp.y, s * 0.45f, s * 0.45f, Color{1.0f, 0.95f, 0.6f, 1.0f});
    }
    // medkits
    for (const auto& m : m_medkits) {
        if (m.taken) continue;
        int tx = static_cast<int>(std::floor(m.pos.x));
        int ty = static_cast<int>(std::floor(m.pos.y));
        if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) continue;
        if (m_seen[TileIndex(tx, ty)] == 0) continue;
        Vec2 sp = WorldToScreen(m.pos, ox, oy, ts);
        float s = ts * 0.34f;
        renderer.DrawRectCentered(sp.x, sp.y, s, s * 0.35f, col::kMedkit);
        renderer.DrawRectCentered(sp.x, sp.y, s * 0.35f, s, col::kMedkit);
    }

    // guards
    for (const auto& g : m_guards) {
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] != 2) continue; // only when currently visible
        Vec2 sp = WorldToScreen(g.pos, ox, oy, ts);
        Color body = col::kGuard;
        if (g.state == GuardState::Alert) body = col::kGuardAlert;
        else if (g.state == GuardState::Suspicious) body = col::kGuardSus;
        float r = ts * 0.34f;
        // body
        renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, body);
        // facing indicator
        Vec2 f = Norm2(g.facing);
        renderer.DrawRectCentered(sp.x + f.x * r * 0.9f, sp.y + f.y * r * 0.9f, r * 0.8f, r * 0.8f, Color{1,1,1,0.35f});
        // suspicion/alert marker
        if (g.state == GuardState::Suspicious) {
            renderer.DrawRectCentered(sp.x, sp.y - r - 4.0f, 4.0f, 8.0f, col::kGuardSus);
            renderer.DrawRectCentered(sp.x, sp.y - r + 2.0f, 4.0f, 2.0f, col::kGuardSus);
        } else if (g.state == GuardState::Alert) {
            renderer.DrawRectCentered(sp.x, sp.y - r - 4.0f, 4.0f, 10.0f, col::kGuardAlert);
        }
    }

    // player
    {
        Vec2 sp = WorldToScreen(m_playerPos, ox, oy, ts);
        Color body = m_sneaking ? col::kPlayerSneak : col::kPlayer;
        if (m_damageCooldown > 0.0f && std::fmod(m_damageCooldown, 0.12f) > 0.06f) {
            body = col::kHudWarn;
        }
        float r = ts * 0.36f;
        renderer.DrawRectCentered(sp.x, sp.y, r * 2.6f, r * 2.6f, col::kPlayerGlow);
        renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, body);
        Vec2 f = Norm2(m_playerFacing);
        renderer.DrawRectCentered(sp.x + f.x * r * 0.9f, sp.y + f.y * r * 0.9f, r * 0.9f, r * 0.9f, Color{0.9f, 0.95f, 1.0f, 0.8f});
        if (m_playerHidden) {
            // small "hidden" halo
            renderer.DrawRectCentered(sp.x, sp.y - r - 5.0f, 10.0f, 3.0f, Color{0.3f, 0.9f, 0.5f, 0.7f});
        }
    }

    // floating texts
    for (const auto& ft : m_floatTexts) {
        float a = Clamp(ft.life / (std::max)(0.001f, ft.maxLife), 0.0f, 1.0f);
        Color c = ft.color; c.a = a;
        Vec2 sp = WorldToScreen(ft.pos, ox, oy, ts);
        DrawTextAt(renderer, ft.text.c_str(), sp.x - 10.0f, sp.y - 18.0f, 14, c);
    }
}

void StealthGame::RenderMinimap(Renderer& renderer) {
    if (!m_showMinimap) return;
    const float scale = 3.0f;
    const float mw = m_mapW * scale;
    const float mh = m_mapH * scale;
    const float pad = 10.0f;
    const float x0 = static_cast<float>(m_width) - mw - pad;
    const float y0 = game::Layout::kHudHeight + pad;
    renderer.DrawRect(x0 - 2, y0 - 2, mw + 4, mh + 4, Color{0,0,0,0.6f});
    for (int y = 0; y < m_mapH; ++y) {
        for (int x = 0; x < m_mapW; ++x) {
            uint8_t vis = m_seen[TileIndex(x, y)];
            if (vis == 0) continue;
            Tile t = m_map[TileIndex(x, y)];
            Color c = col::kFloor;
            if (t == Tile::Wall) c = Color{0.28f,0.30f,0.36f,1.0f};
            else if (t == Tile::Exit) c = col::kExit;
            else if (t == Tile::Shadow) c = Color{0.08f,0.10f,0.16f,1.0f};
            if (vis == 1) { c.r *= 0.5f; c.g *= 0.5f; c.b *= 0.5f; }
            renderer.DrawRect(x0 + x * scale, y0 + y * scale, scale, scale, c);
        }
    }
    // player dot
    renderer.DrawRectCentered(x0 + m_playerPos.x * scale, y0 + m_playerPos.y * scale, 3.0f, 3.0f, col::kPlayer);
    // guards (only if visible)
    for (const auto& g : m_guards) {
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] != 2) continue;
        Color gc = (g.state == GuardState::Alert) ? col::kGuardAlert : col::kGuard;
        renderer.DrawRectCentered(x0 + g.pos.x * scale, y0 + g.pos.y * scale, 2.5f, 2.5f, gc);
    }
}

