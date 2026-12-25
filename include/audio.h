#pragma once
#include <string>
#include <windows.h>

namespace game {

class Audio {
public:
    Audio() = default;
    ~Audio() { Shutdown(); }

    bool Open(const std::wstring& path);
    void PlayLoop();
    void Stop();
    void SetVolume(float volume01); // 0..1
    bool IsOpen() const { return m_open; }
    bool IsPlaying() const { return m_playing; }
    void Shutdown();

private:
    bool Send(const std::wstring& cmd);
    bool m_open = false;
    bool m_playing = false;
    float m_volume = 0.7f;
};

} // namespace game
