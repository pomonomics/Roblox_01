#include <iostream>
#include "sdk/Roblox.h"
#include "overlay/Overlay.h"
#include "Config.h"

int main() {
    std::cout << "Roblox External ESP (macOS)" << std::endl;
    std::cout << "Starting Overlay..." << std::endl;
    
    Roblox game;
    // Try to attach, but don't block overlay if game not found yet?
    // Actually, usually we wait for game.
    
    if (game.Attach()) {
        std::cout << "Attached!" << std::endl;
    } else {
        std::cout << "Game not found, running overlay anyway (will scan in background)." << std::endl;
    }

    Overlay overlay(game);
    if (!overlay.Init()) {
        std::cerr << "Failed to init overlay!" << std::endl;
        return 1;
    }
    
    overlay.Loop();
    
    return 0;
}
