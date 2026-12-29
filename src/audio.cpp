#include "audio.h"
#include <mmsystem.h>
#include <algorithm>
#include <cmath>

namespace game {
namespace {
std::wstring Quote(const std::wstring& s) {
    return L"\"" + s + L"\"";
}
float Clamp01(float v) { return (std::max)(0.0f, (std::min)(1.0f, v)); }
}

bool Audio::OpenAlias(const std::wstring& path, const std::wstring& alias) {
    // WAV plays best as waveaudio; mp3/m4a as mpegvideo. Try both.
    const bool isWav = (path.size() >= 4 && (path.rfind(L".wav") == path.size() - 4 || path.rfind(L".WAV") == path.size() - 4));
    std::wstring type = isWav ? L"waveaudio" : L"mpegvideo";
    std::wstring cmd = L"open " + Quote(path) + L" type " + type + L" alias " + alias;
    MCIERROR err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        cmd = L"open " + Quote(path) + L" alias " + alias;
        err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
        if (err != 0) return false;
    }
    return true;
}

void Audio::SetAliasVolume(const std::wstring& alias, float volume01) {
    const int v = static_cast<int>(Clamp01(volume01) * 1000.0f);
    int& cache = (alias == L"sh_stealth") ? m_stealthVolCmd : m_alertVolCmd;
    if (cache == v) return; // avoid flooding MCI with identical commands every frame
    cache = v;
    std::wstring cmd = L"setaudio " + alias + L" volume to " + std::to_wstring(v);
    mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
}

void Audio::PlayLoop(const std::wstring& alias) {
    std::wstring cmd = L"play " + alias + L" from 0 repeat";
    mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
}

void Audio::StopAlias(const std::wstring& alias) {
    std::wstring cmd = L"stop " + alias;
    mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
}

bool Audio::Open(const std::wstring& stealthPath, const std::wstring& alertPath) {
    Shutdown();
    m_stealthVolCmd = -1;
    m_alertVolCmd = -1;
    bool okStealth = OpenAlias(stealthPath, L"sh_stealth");
    bool okAlert = OpenAlias(alertPath, L"sh_alert");
    m_open = okStealth || okAlert;
    if (okStealth) { SetAliasVolume(L"sh_stealth", 0.0f); PlayLoop(L"sh_stealth"); }
    if (okAlert)   { SetAliasVolume(L"sh_alert", 0.0f);   PlayLoop(L"sh_alert"); }
    // Apply initial mix.
    m_alertMix = 0.0f;
    Update(0.0f, 0.0f);
    return m_open;
}

void Audio::SetMasterVolume(float volume01) {
    m_masterVolume = Clamp01(volume01);
}

void Audio::SetEnabled(bool enabled) {
    m_enabled = enabled;
    if (!m_open) return;
    if (!m_enabled) {
        SetAliasVolume(L"sh_stealth", 0.0f);
        SetAliasVolume(L"sh_alert", 0.0f);
    }
}

void Audio::PlayTick() {
    if (!m_enabled || m_tickPath.empty()) return;
    PlaySoundW(m_tickPath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

void Audio::Update(float dt, float alertTarget01) {
    if (!m_open) return;
    if (!m_enabled) {
        SetAliasVolume(L"sh_stealth", 0.0f);
        SetAliasVolume(L"sh_alert", 0.0f);
        return;
    }

    float target = Clamp01(alertTarget01);
    // Fade toward target smoothly.
    if (m_alertMix < target) {
        m_alertMix = (std::min)(target, m_alertMix + m_fadeSpeed * dt);
    } else if (m_alertMix > target) {
        m_alertMix = (std::max)(target, m_alertMix - m_fadeSpeed * dt);
    }

    // Crossfade: stealth stays as base but ducks a bit when alert is high.
    float stealthVol = m_masterVolume * (1.0f - 0.35f * m_alertMix);
    float alertVol = m_masterVolume * m_alertMix;
    SetAliasVolume(L"sh_stealth", stealthVol);
    SetAliasVolume(L"sh_alert", alertVol);
}

void Audio::Shutdown() {
    if (!m_open) return;
    mciSendStringW(L"stop sh_stealth", nullptr, 0, nullptr);
    mciSendStringW(L"close sh_stealth", nullptr, 0, nullptr);
    mciSendStringW(L"stop sh_alert", nullptr, 0, nullptr);
    mciSendStringW(L"close sh_alert", nullptr, 0, nullptr);
    m_open = false;
    m_stealthVolCmd = -1;
    m_alertVolCmd = -1;
}

} // namespace game

