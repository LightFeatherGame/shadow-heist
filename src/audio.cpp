#include "audio.h"
#include <mmsystem.h>
#include <algorithm>

namespace game {
namespace {
std::wstring Quote(const std::wstring& s) {
    return L"\"" + s + L"\"";
}
}

bool Audio::Send(const std::wstring& cmd) {
    mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
    // mciSendString returns 0 on success; but we keep it simple and non-fatal.
    return true;
}

bool Audio::Open(const std::wstring& path) {
    Shutdown();
    // mpegvideo works for mp3; waveaudio for wav. "type mpegvideo" is explicit.
    std::wstring cmd = L"open " + Quote(path) + L" type mpegvideo alias shmusic";
    MCIERROR err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        // fallback: let MCI guess type
        cmd = L"open " + Quote(path) + L" alias shmusic";
        err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
        if (err != 0) return false;
    }
    m_open = true;
    SetVolume(m_volume);
    return true;
}

void Audio::PlayLoop() {
    if (!m_open) return;
    mciSendStringW(L"play shmusic from 0 repeat", nullptr, 0, nullptr);
    m_playing = true;
}

void Audio::Stop() {
    if (!m_open) return;
    mciSendStringW(L"stop shmusic", nullptr, 0, nullptr);
    m_playing = false;
}

void Audio::SetVolume(float volume01) {
    m_volume = (std::max)(0.0f, (std::min)(1.0f, volume01));
    if (!m_open) return;
    // MCI volume range is 0..1000
    int v = static_cast<int>(m_volume * 1000.0f);
    std::wstring cmd = L"setaudio shmusic volume to " + std::to_wstring(v);
    mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
}

void Audio::Shutdown() {
    if (!m_open) return;
    mciSendStringW(L"stop shmusic", nullptr, 0, nullptr);
    mciSendStringW(L"close shmusic", nullptr, 0, nullptr);
    m_open = false;
    m_playing = false;
}

} // namespace game


