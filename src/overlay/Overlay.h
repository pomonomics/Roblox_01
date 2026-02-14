#pragma once
#include <GLFW/glfw3.h>
#include "sdk/Roblox.h"
#include "Config.h"

class Overlay {
private:
    GLFWwindow* window = nullptr;
    int width = 1920;
    int height = 1080;
    
    Roblox& game; // Reference to game SDK

    void DrawMenu();
    void DrawESP();
    
public:
    Overlay(Roblox& gameInstance);
    ~Overlay();
    
    bool Init();
    void Loop();
    
    // Check if should close
    bool ShouldClose();
};
