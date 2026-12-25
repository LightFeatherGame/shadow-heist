#include "lightfeather_engine.h"
#include "stealth_game.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    lightfeather::EngineConfig config;
    config.windowTitle = L"Shadow Heist (LightFeather Engine / DirectX 11)";
    config.windowClass = L"ShadowHeistWindow";
    config.width = 1280;
    config.height = 720;

    lightfeather::Engine engine(config);
    StealthGame game;
    return engine.Run(game);
}
