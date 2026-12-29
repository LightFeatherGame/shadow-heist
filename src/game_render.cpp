#include "stealth_game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace lightfeather;
namespace rul = game::Rules;
namespace col = game::Colors;
namespace txt = game::Text;

static float Len2(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
static Vec2 Norm2(Vec2 v) { float l = Len2(v); return l > 0.0001f ? Vec2{ v.x / l, v.y / l } : Vec2{ 0,0 }; }

Vec2 StealthGame::WorldToScreen(const Vec2& world, float ox, float oy, float ts) const {
    return { ox + world.x * ts, oy + world.y * ts };
}

void StealthGame::DrawRing(Renderer& renderer, const Vec2& center, float radiusPx, const Color& color,
                           float thickness, int segments) {
    if (radiusPx < 1.0f || segments < 8) return;
    for (int i = 0; i < segments; ++i) {
        float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(segments);
        renderer.DrawRectCentered(center.x + std::cos(a) * radiusPx, center.y + std::sin(a) * radiusPx,
                                  thickness, thickness, color);
    }
}

void StealthGame::RenderWorld(Renderer& renderer) {
    const float hudH = game::Layout::kHudHeight;
    const float availW = static_cast<float>(m_width);
    const float availH = static_cast<float>(m_height) - hudH;
    float ts = std::floor((std::min)(availW / static_cast<float>(m_mapW), availH / static_cast<float>(m_mapH)));
    if (ts < 8.0f) ts = 8.0f;
    const float mapPxW = ts * m_mapW;
    const float mapPxH = ts * m_mapH;
    const float ox = std::floor((availW - mapPxW) * 0.5f);
    const float oy = std::floor(hudH + (availH - mapPxH) * 0.5f);

    const auto& bd = game::BiomeDefs(m_biome);
    renderer.DrawRect(0.0f, hudH, availW, availH, bd.bg);

    RenderMap(renderer, ox, oy, ts);
    RenderVisionCones(renderer, ox, oy, ts);

    // Noise rings from thrown stones / clatters.
    for (const auto& r : m_noiseRings) {
        float t = 1.0f - (std::max)(0.0f, r.life) / r.maxLife;
        Color c = r.color;
        c.a = (1.0f - t) * 0.75f;
        Vec2 sp = WorldToScreen(r.pos, ox, oy, ts);
        DrawRing(renderer, sp, r.radius * ts, c, 3.0f, 32);
    }

    RenderEntities(renderer, ox, oy, ts);

    // Floor intro banner (floor, biome, objective).
    if (m_floorIntroTimer > 0.0f) {
        char buf[96];
        const float alpha = Clamp(m_floorIntroTimer / 0.4f, 0.0f, 1.0f);
        Color c = col::kTitle; c.a = alpha;
        std::snprintf(buf, sizeof(buf), "FLOOR %d / %d - %s", m_floor, m_maxFloors, bd.name);
        DrawGlowText(renderer, buf, m_width * 0.5f, hudH + availH * 0.38f, 5.5f, c);
        Color c2 = col::kTitleDim; c2.a = alpha;
        char obj[128];
        const char* keyTxt = !m_needKey ? "" : (m_hasKey ? "  |  KEY: STOLEN" : "  |  KEY: LOCKED");
        std::snprintf(obj, sizeof(obj), "OBJECTIVE: %s%s", ObjectiveTitle(), keyTxt);
        DrawBigText(renderer, obj, m_width * 0.5f, hudH + availH * 0.38f + 46.0f, 2.6f, c2);
        if (m_floorReinforcements > 0) {
            char rb[64];
            std::snprintf(rb, sizeof(rb), "ALARM ESCALATION: +%d GUARDS", m_floorReinforcements);
            Color cr = col::kAlarm; cr.a = alpha;
            DrawBigText(renderer, rb, m_width * 0.5f, hudH + availH * 0.38f + 76.0f, 2.2f, cr);
        }
        Color cu = col::kDisguise; cu.a = alpha * 0.85f;
        float uniformY = hudH + availH * 0.38f + (m_floorReinforcements > 0 ? 102.0f : 78.0f);
        DrawBigText(renderer, txt::kDisguiseIntroHint, m_width * 0.5f, uniformY, 1.9f, cu);
    }

    // Disguise break / loss toast.
    if (m_disguiseToastTimer > 0.0f && !m_disguiseToast.empty()) {
        float a = Clamp(m_disguiseToastTimer / 0.35f, 0.0f, 1.0f);
        Color tc = col::kDisguiseBroke; tc.a = a;
        DrawBigText(renderer, m_disguiseToast.c_str(), m_width * 0.5f, hudH + 58.0f, 3.2f, tc);
    }

    // Interaction hint at an exit or a uniform locker.
    bool nearLocker = false;
    for (const auto& dp : m_disguises) {
        if (dp.taken) continue;
        if (Len2(m_playerPos - dp.pos) <= rul::kDisguisePickupRange) { nearLocker = true; break; }
    }
    if (m_onExit) {
        const char* msg = nullptr;
        Color c = col::kExit;
        if (m_needKey && !m_hasKey) {
            msg = "LOCKED - STEAL THE KEY FROM THE KEY CARRIER";
            c = col::kLockedExit;
        } else if (m_objective == Objective::StealRelic && !m_relic.taken) {
            msg = "STEAL THE RELIC FIRST";
            c = col::kRelic;
        } else if (m_objective == Objective::Rescue && !m_npc.freed) {
            msg = "FREE THE PRISONER FIRST";
            c = col::kNpcBody;
        } else if (m_floor >= m_maxFloors) {
            msg = "PRESS E TO ESCAPE WITH THE LOOT";
        } else {
            msg = "PRESS E TO DESCEND";
        }
        float w = FontForHeight(16).Measure(msg);
        DrawTextAt(renderer, msg, m_width * 0.5f - w * 0.5f, oy + mapPxH - 34.0f, 16, c);
    } else if (nearLocker) {
        const bool slotEmpty = (m_disguiseOwned == DisguiseKind::None && !m_disguiseActive);
        const char* msg = slotEmpty ? txt::kDisguisePickPrompt
                        : (m_disguiseActive ? txt::kDisguiseAlreadyOn : txt::kDisguiseSlotPrompt);
        Color c = slotEmpty ? col::kDisguise : col::kHudWarn;
        float w = FontForHeight(16).Measure(msg);
        DrawTextAt(renderer, msg, m_width * 0.5f - w * 0.5f, oy + mapPxH - 34.0f, 16, c);
    }
}

void StealthGame::RenderMap(Renderer& renderer, float ox, float oy, float ts) {
    const auto& bd = game::BiomeDefs(m_biome);
    const bool exitLocked = (m_needKey && !m_hasKey);
    for (int y = 0; y < m_mapH; ++y) {
        for (int x = 0; x < m_mapW; ++x) {
            const int idx = TileIndex(x, y);
            const uint8_t vis = m_seen[idx];
            if (vis == 0) continue;
            const Tile t = m_map[idx];
            const float px = ox + x * ts;
            const float py = oy + y * ts;

            if (t == Tile::Wall) {
                renderer.DrawRect(px, py, ts, ts, bd.wall);
                renderer.DrawRect(px + 1, py + 1, ts - 2, (std::max)(1.0f, ts * 0.18f), bd.wallTop);
            } else if (t == Tile::Exit) {
                Color base = ((x + y) % 2 == 0) ? bd.floorA : bd.floorB;
                renderer.DrawRect(px, py, ts, ts, base);
                Color glow = exitLocked ? col::kLockedGlow : col::kExitGlow;
                Color core = exitLocked ? col::kLockedExit : col::kExit;
                renderer.DrawRectCentered(px + ts * 0.5f, py + ts * 0.5f, ts * 1.6f, ts * 1.6f, glow);
                renderer.DrawRectCentered(px + ts * 0.5f, py + ts * 0.5f, ts * 0.7f, ts * 0.7f, core);
            } else {
                Color c = ((x + y) % 2 == 0) ? bd.floorA : bd.floorB;
                if (t == Tile::Shadow) c = ((x + y) % 2 == 0) ? bd.shadowA : bd.shadowB;
                if (t == Tile::Door) c = col::kDoor;
                renderer.DrawRect(px, py, ts, ts, c);
                if (t == Tile::Shadow) {
                    renderer.DrawRect(px + 1, py + 1, ts - 2, ts - 2, Color{ 0,0,0,0.15f });
                }
            }
            if (t != Tile::Wall) {
                const ZoneTag z = (m_zone.size() == m_map.size()) ? static_cast<ZoneTag>(m_zone[idx]) : ZoneTag::Public;
                if (z == ZoneTag::Patrol) renderer.DrawRect(px, py, ts, ts, col::kZonePatrol);
                else if (z == ZoneTag::Restricted) renderer.DrawRect(px, py, ts, ts, col::kZoneRestricted);
            }
            if (vis == 1) {
                renderer.DrawRect(px, py, ts, ts, col::kFogSeen);
            } else if (vis == 2 && m_showFov) {
                // Cover highlight: red = a guard can see this tile, green = shadow cover.
                if (m_exposed[idx]) {
                    renderer.DrawRect(px, py, ts, ts, col::kExposed);
                    renderer.DrawRect(px + 1, py + 1, ts - 2, ts - 2, Color{ col::kExposed.r, col::kExposed.g, col::kExposed.b, 0.35f });
                } else if (t == Tile::Shadow) {
                    renderer.DrawRect(px + 2, py + 2, ts - 4, ts - 4, col::kCover);
                }
            }
        }
    }
}

void StealthGame::RenderVisionCones(Renderer& renderer, float ox, float oy, float ts) {
    if (!m_showFov) return;
    for (const auto& g : m_guards) {
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] == 0) continue;

        Color cone = col::kVision;
        Color lineCol = col::kGuardNotice;
        if (g.state == GuardState::Alert) { cone = col::kVisionAlert; lineCol = col::kGuardChase; }
        else if (g.state == GuardState::Searching) { cone = col::kVisionSus; lineCol = col::kGuardSearch; }
        else if (g.state == GuardState::Suspicious) { cone = col::kVisionSus; lineCol = col::kGuardNotice; }
        if (g.kind == GuardKind::Camera) {
            cone.r = 0.65f; cone.g = 0.80f; cone.b = 1.0f; cone.a = (g.state == GuardState::Patrol) ? 0.10f : 0.16f;
        }

        // A fooled guard's vision cone visually shrinks to close range while
        // the uniform is active; a ring marks the 360-degree close-range danger.
        const bool fooled = DisguiseFools(g);
        float viewDist = GuardViewDist(g);
        if (fooled) viewDist = (std::min)(viewDist, rul::kDisguiseCloseRange);
        const float halfAngle = GuardViewHalfAngle(g);
        const float baseAng = std::atan2(g.facing.y, g.facing.x);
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
                if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) continue;
                if (m_seen[TileIndex(tx, ty)] == 0) continue;
                Vec2 sp = WorldToScreen({ wx, wy }, ox, oy, ts);
                float s = (std::max)(2.0f, ts * 0.35f);
                renderer.DrawRectCentered(sp.x, sp.y, s, s, cone);
            }
        }

        // Line of sight to the player when the guard currently sees them.
        if (g.seesPlayer) {
            Vec2 a = WorldToScreen(g.pos, ox, oy, ts);
            Vec2 b = WorldToScreen(m_playerPos, ox, oy, ts);
            const int dots = 16;
            for (int i = 2; i < dots; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(dots);
                float x = a.x + (b.x - a.x) * t;
                float y = a.y + (b.y - a.y) * t;
                renderer.DrawRectCentered(x, y, 3.5f, 3.5f, lineCol);
            }
        }
        if (fooled) {
            Vec2 gsp = WorldToScreen(g.pos, ox, oy, ts);
            Color ring = col::kDisguise; ring.a = 0.55f;
            DrawRing(renderer, gsp, rul::kDisguiseCloseRange * ts, ring, 2.0f, 48);
        }
    }
}

void StealthGame::RenderEntities(Renderer& renderer, float ox, float oy, float ts) {
    // Guard uniform lockers
    for (const auto& dp : m_disguises) {
        if (dp.taken) continue;
        int tx = static_cast<int>(std::floor(dp.pos.x));
        int ty = static_cast<int>(std::floor(dp.pos.y));
        if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) continue;
        if (m_seen[TileIndex(tx, ty)] == 0) continue;
        Vec2 sp = WorldToScreen(dp.pos, ox, oy, ts);
        float pulse = 0.75f + 0.25f * std::sin(m_time * 4.0f);
        renderer.DrawRectCentered(sp.x, sp.y, ts * 1.15f, ts * 1.15f,
                                  Color{ col::kDisguise.r, col::kDisguise.g, col::kDisguise.b, 0.08f + 0.08f * pulse });
        renderer.DrawRectCentered(sp.x, sp.y, ts * 0.62f, ts * 0.78f, col::kLocker);
        renderer.DrawRectCentered(sp.x, sp.y - ts * 0.34f, ts * 0.68f, ts * 0.12f, col::kLockerTop);
        // Uniform icon: jacket + cap + badge
        renderer.DrawRectCentered(sp.x, sp.y + ts * 0.06f, ts * 0.30f, ts * 0.26f, col::kDisguiseBody);
        renderer.DrawRectCentered(sp.x, sp.y - ts * 0.11f, ts * 0.34f, ts * 0.08f, col::kDisguiseCap);
        renderer.DrawRectCentered(sp.x, sp.y + ts * 0.06f, ts * 0.09f, ts * 0.09f, col::kKey);
        renderer.DrawRectCentered(sp.x + ts * 0.23f, sp.y + ts * 0.04f, 2.5f, ts * 0.14f, col::kLockerTop);
    }
    // Loot
    for (const auto& it : m_loot) {
        if (it.taken) continue;
        int tx = static_cast<int>(std::floor(it.pos.x));
        int ty = static_cast<int>(std::floor(it.pos.y));
        if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) continue;
        if (m_seen[TileIndex(tx, ty)] == 0) continue;
        Vec2 sp = WorldToScreen(it.pos, ox, oy, ts);
        float s = ts * (it.big ? 0.42f : 0.32f);
        renderer.DrawRectCentered(sp.x, sp.y, s * 1.6f, s * 1.6f, Color{ col::kGold.r, col::kGold.g, col::kGold.b, 0.15f });
        renderer.DrawRectCentered(sp.x, sp.y, s, s, col::kGold);
        renderer.DrawRectCentered(sp.x, sp.y, s * 0.45f, s * 0.45f, Color{ 1.0f, 0.95f, 0.6f, 1.0f });
    }
    // Medkits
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
    // Relic (objective item)
    if (m_relic.present && !m_relic.taken) {
        int tx = static_cast<int>(std::floor(m_relic.pos.x));
        int ty = static_cast<int>(std::floor(m_relic.pos.y));
        if (tx >= 0 && ty >= 0 && tx < m_mapW && ty < m_mapH && m_seen[TileIndex(tx, ty)] != 0) {
            Vec2 sp = WorldToScreen(m_relic.pos, ox, oy, ts);
            float pulse = 0.75f + 0.25f * std::sin(m_time * 5.0f);
            renderer.DrawRectCentered(sp.x, sp.y, ts * 1.3f, ts * 1.3f, col::kRelicGlow);
            renderer.DrawRectCentered(sp.x, sp.y, ts * 0.48f * pulse, ts * 0.48f, col::kRelic);
            renderer.DrawRectCentered(sp.x, sp.y, ts * 0.48f, ts * 0.48f * pulse, col::kRelic);
            renderer.DrawRectCentered(sp.x, sp.y, ts * 0.2f, ts * 0.2f, Color{ 0.98f, 0.9f, 1.0f, 1.0f });
        }
    }
    // Rescue NPC
    if (m_npc.present) {
        int tx = static_cast<int>(std::floor(m_npc.pos.x));
        int ty = static_cast<int>(std::floor(m_npc.pos.y));
        if (tx >= 0 && ty >= 0 && tx < m_mapW && ty < m_mapH && m_seen[TileIndex(tx, ty)] != 0) {
            Vec2 sp = WorldToScreen(m_npc.pos, ox, oy, ts);
            float r = ts * 0.30f;
            renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, m_npc.freed ? col::kNpcBody : Color{ 0.22f, 0.55f, 0.42f, 1.0f });
            if (!m_npc.freed) {
                // cage bars
                renderer.DrawRectCentered(sp.x - r, sp.y, 2.5f, r * 2.4f, col::kNpcCage);
                renderer.DrawRectCentered(sp.x + r, sp.y, 2.5f, r * 2.4f, col::kNpcCage);
                renderer.DrawRectCentered(sp.x, sp.y - r, r * 2.4f, 2.5f, col::kNpcCage);
                renderer.DrawRectCentered(sp.x, sp.y + r, r * 2.4f, 2.5f, col::kNpcCage);
            }
            if (m_objective == Objective::Rescue && !m_npc.freed) {
                // exclamation marker
                renderer.DrawRectCentered(sp.x, sp.y - r - 10.0f, 4.0f, 9.0f, col::kNpcBody);
            }
        }
    }

    // Guards
    for (const auto& g : m_guards) {
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] != 2) continue;

        Color base = col::kGuard;
        if (g.kind == GuardKind::Dog) base = col::kDogBody;
        else if (g.kind == GuardKind::Captain) base = col::kCaptainBody;
        else if (g.kind == GuardKind::Camera) base = col::kCameraBody;
        else if (g.kind == GuardKind::Warden) base = col::kWardenBody;

        Color body = base;
        Color stateCol = col::kGuardNotice;
        if (g.state == GuardState::Suspicious) { body = col::kGuardNotice; stateCol = col::kGuardNotice; }
        else if (g.state == GuardState::Searching) { body = col::kGuardSearch; stateCol = col::kGuardSearch; }
        else if (g.state == GuardState::Alert) { body = col::kGuardChase; stateCol = col::kGuardChase; }

        Vec2 sp = WorldToScreen(g.pos, ox, oy, ts);
        float scale = 1.0f;
        if (g.kind == GuardKind::Dog) scale = 0.72f;
        else if (g.kind == GuardKind::Camera) scale = 0.82f;
        else if (g.kind == GuardKind::Captain) scale = 1.12f;
        else if (g.kind == GuardKind::Warden) scale = 1.32f;
        float r = ts * 0.34f * scale;

        if (g.kind == GuardKind::Camera) {
            renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, Color{ 0.08f, 0.09f, 0.12f, 1.0f });
            renderer.DrawRectCentered(sp.x, sp.y, r * 1.5f, r * 1.5f, body);
            Vec2 f = Norm2(g.facing);
            renderer.DrawRectCentered(sp.x + f.x * r * 0.7f, sp.y + f.y * r * 0.7f, r * 0.55f, r * 0.55f,
                                      g.state == GuardState::Patrol ? Color{ 0.85f, 0.92f, 1.0f, 0.9f } : stateCol);
        } else {
            renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, body);
            if (g.kind == GuardKind::Dog) {
                // ears
                renderer.DrawRectCentered(sp.x - r * 0.55f, sp.y - r * 0.95f, r * 0.4f, r * 0.5f, body);
                renderer.DrawRectCentered(sp.x + r * 0.55f, sp.y - r * 0.95f, r * 0.4f, r * 0.5f, body);
            }
            Vec2 f = Norm2(g.facing);
            renderer.DrawRectCentered(sp.x + f.x * r * 0.9f, sp.y + f.y * r * 0.9f, r * 0.75f, r * 0.75f, Color{ 1,1,1,0.4f });
            if (g.kind == GuardKind::Warden) {
                // crown-like marker
                renderer.DrawRectCentered(sp.x, sp.y - r * 1.1f, r * 1.2f, r * 0.3f, col::kWardenBody);
            }
        }

        // Suspicion meter above the guard.
        if (g.suspicion > 0.02f || g.state != GuardState::Patrol) {
            float bw = (std::max)(22.0f, ts * 1.5f);
            float bx = sp.x - bw * 0.5f;
            float by = sp.y - r - 12.0f;
            renderer.DrawRect(bx - 1.0f, by - 1.0f, bw + 2.0f, 6.0f, Color{ 0.02f, 0.03f, 0.05f, 0.9f });
            float frac = Clamp(g.suspicion, 0.0f, 1.0f);
            if (frac > 0.02f) renderer.DrawRect(bx, by, bw * frac, 4.0f, stateCol);

            const char* icon = nullptr;
            if (g.state == GuardState::Suspicious) icon = "?";
            else if (g.state == GuardState::Searching) icon = "??";
            else if (g.state == GuardState::Alert) icon = "!";
            if (icon) {
                float iw = FontForHeight(13).Measure(icon);
                DrawTextAt(renderer, icon, sp.x - iw * 0.5f, by - 15.0f, 13, stateCol);
            }
        }

        // Key icon for key carriers.
        if (g.hasKey) {
            float kx = sp.x + r * 1.05f;
            float ky = sp.y - r * 0.9f;
            renderer.DrawRectCentered(kx, ky, 4.0f, 9.0f, col::kKey);
            renderer.DrawRectCentered(kx - 3.0f, ky - 2.0f, 4.0f, 3.0f, col::kKey);
        }
    }

    // Player
    {
        Vec2 sp = WorldToScreen(m_playerPos, ox, oy, ts);
        const bool disguised = m_disguiseActive;
        Color body = m_sneaking ? col::kPlayerSneak : col::kPlayer;
        Color glow = col::kPlayerGlow;
        if (disguised) {
            body = m_sneaking ? col::kDisguiseSneak : col::kDisguiseBody;
            glow = col::kDisguiseGlow;
            if (m_disguiseTimer <= rul::kDisguiseTickWindow) {
                float p = 0.5f + 0.5f * std::sin(m_time * 14.0f);
                glow = Color{ 1.0f, 0.25f, 0.25f, 0.14f + 0.22f * p };
            }
            if (m_disguiseBreakTimer > 0.0f) body = col::kDisguiseBroke;
        }
        if (m_damageCooldown > 0.0f && std::fmod(m_damageCooldown, 0.12f) > 0.06f) {
            body = col::kHudWarn;
        }
        float r = ts * 0.36f;
        renderer.DrawRectCentered(sp.x, sp.y, r * 2.6f, r * 2.6f, glow);
        renderer.DrawRectCentered(sp.x, sp.y, r * 2.0f, r * 2.0f, body);
        if (disguised) {
            // Guard cap + badge so the silhouette reads as a uniform, not the blue thief.
            renderer.DrawRectCentered(sp.x, sp.y - r * 0.95f, r * 2.16f, r * 0.42f, col::kDisguiseCap);
            renderer.DrawRectCentered(sp.x - r * 0.52f, sp.y + r * 0.12f, r * 0.42f, r * 0.42f, col::kKey);
        }
        Vec2 f = Norm2(m_playerFacing);
        renderer.DrawRectCentered(sp.x + f.x * r * 0.9f, sp.y + f.y * r * 0.9f, r * 0.9f, r * 0.9f, Color{ 0.9f, 0.95f, 1.0f, 0.8f });
        if (m_playerHidden && !disguised) {
            renderer.DrawRectCentered(sp.x, sp.y - r - 5.0f, 10.0f, 3.0f, Color{ 0.3f, 0.9f, 0.5f, 0.7f });
        }
        // Noise radius preview while moving (noise is never disabled by a disguise).
        if (m_showFov && m_playerMoving && m_playerNoiseRadius > 0.01f) {
            Color nc = m_sneaking ? Color{ 0.35f, 0.75f, 1.0f, 0.30f } : Color{ 1.0f, 0.82f, 0.25f, 0.34f };
            DrawRing(renderer, sp, m_playerNoiseRadius * ts, nc, 2.0f, 36);
        }
    }

    // Thrown stone in flight
    if (m_stone.active) {
        Vec2 sp = WorldToScreen(m_stone.pos, ox, oy, ts);
        renderer.DrawRectCentered(sp.x, sp.y, (std::max)(4.0f, ts * 0.22f), (std::max)(4.0f, ts * 0.22f), col::kStone);
    }

    // Floating texts
    for (const auto& ft : m_floatTexts) {
        float a = Clamp(ft.life / (std::max)(0.001f, ft.maxLife), 0.0f, 1.0f);
        Color c = ft.color; c.a = a;
        Vec2 sp = WorldToScreen(ft.pos, ox, oy, ts);
        float w = FontForHeight(14).Measure(ft.text.c_str());
        DrawTextAt(renderer, ft.text.c_str(), sp.x - w * 0.5f, sp.y - 18.0f, 14, c);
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
    const auto& bd = game::BiomeDefs(m_biome);
    renderer.DrawRect(x0 - 2, y0 - 2, mw + 4, mh + 4, Color{ 0,0,0,0.6f });
    const bool exitLocked = (m_needKey && !m_hasKey);
    for (int y = 0; y < m_mapH; ++y) {
        for (int x = 0; x < m_mapW; ++x) {
            uint8_t vis = m_seen[TileIndex(x, y)];
            if (vis == 0) continue;
            Tile t = m_map[TileIndex(x, y)];
            Color c = bd.floorA;
            if (t == Tile::Wall) c = Color{ bd.wallTop.r + 0.08f, bd.wallTop.g + 0.08f, bd.wallTop.b + 0.08f, 1.0f };
            else if (t == Tile::Exit) c = exitLocked ? col::kLockedExit : col::kExit;
            else if (t == Tile::Shadow) c = Color{ bd.shadowA.r, bd.shadowA.g + 0.02f, bd.shadowA.b + 0.06f, 1.0f };
            if (t != Tile::Wall && m_zone.size() == m_map.size()) {
                ZoneTag z = static_cast<ZoneTag>(m_zone[TileIndex(x, y)]);
                if (z == ZoneTag::Patrol) { c.r *= 0.85f; c.g *= 0.95f; c.b = (std::min)(1.0f, c.b + 0.20f); }
                else if (z == ZoneTag::Restricted) { c.r = (std::min)(1.0f, c.r + 0.22f); c.g *= 0.72f; c.b *= 0.78f; }
            }
            if (vis == 1) { c.r *= 0.5f; c.g *= 0.5f; c.b *= 0.5f; }
            renderer.DrawRect(x0 + x * scale, y0 + y * scale, scale, scale, c);
        }
    }
    auto marker = [&](const Vec2& pos, const Color& color, float size) {
        int tx = (int)std::floor(pos.x), ty = (int)std::floor(pos.y);
        if (tx < 0 || ty < 0 || tx >= m_mapW || ty >= m_mapH) return;
        if (m_seen[TileIndex(tx, ty)] == 0) return;
        renderer.DrawRectCentered(x0 + pos.x * scale, y0 + pos.y * scale, size, size, color);
    };
    if (m_relic.present && !m_relic.taken) marker(m_relic.pos, col::kRelic, 3.5f);
    if (m_npc.present) marker(m_npc.pos, col::kNpcBody, 3.5f);
    for (const auto& dp : m_disguises) {
        if (!dp.taken) marker(dp.pos, col::kDisguise, 3.5f);
    }
    // Guards (only when currently visible)
    for (const auto& g : m_guards) {
        int gx = static_cast<int>(std::floor(g.pos.x));
        int gy = static_cast<int>(std::floor(g.pos.y));
        if (gx < 0 || gy < 0 || gx >= m_mapW || gy >= m_mapH) continue;
        if (m_seen[TileIndex(gx, gy)] != 2) continue;
        Color gc = col::kGuard;
        if (g.state == GuardState::Suspicious) gc = col::kGuardNotice;
        else if (g.state == GuardState::Searching) gc = col::kGuardSearch;
        else if (g.state == GuardState::Alert) gc = col::kGuardChase;
        renderer.DrawRectCentered(x0 + g.pos.x * scale, y0 + g.pos.y * scale, 2.5f, 2.5f, gc);
        if (g.hasKey) renderer.DrawRectCentered(x0 + g.pos.x * scale, y0 + g.pos.y * scale - 3.0f, 3.0f, 3.0f, col::kKey);
    }
    // Player dot
    renderer.DrawRectCentered(x0 + m_playerPos.x * scale, y0 + m_playerPos.y * scale, 3.0f, 3.0f, col::kPlayer);
}
