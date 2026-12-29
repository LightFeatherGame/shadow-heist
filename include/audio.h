#pragma once
#include <string>
#include <windows.h>

namespace game {

class Audio {
public:
    Audio() = default;
    ~Audio() { Shutdown(); }

    bool Open(const std::wstring& stealthPath, const std::wstring& alertPath);
    void Update(float dt, float alertTarget01); // 0 = stealth only, 1 = alert
    void SetMasterVolume(float volume01);
    void SetEnabled(bool enabled);
    void SetTickPath(const std::wstring& path) { m_tickPath = path; }
    void PlayTick(); // short UI/gameplay tick (disguise timer warning)
    bool IsEnabled() const { return m_enabled; }
    bool IsOpen() const { return m_open; }
    void Shutdown();

private:
    bool OpenAlias(const std::wstring& path, const std::wstring& alias);
    void SetAliasVolume(const std::wstring& alias, float volume01);
    void PlayLoop(const std::wstring& alias);
    void StopAlias(const std::wstring& alias);

    bool m_open = false;
    bool m_enabled = true;
    float m_masterVolume = 0.7f;
    float m_alertMix = 0.0f;      // current mix 0..1
    float m_fadeSpeed = 1.8f;     // mix units per second (smooth)
    int m_stealthVolCmd = -1;     // last volume sent to MCI (0..1000)
    int m_alertVolCmd = -1;
    std::wstring m_tickPath;
};

} // namespace game
