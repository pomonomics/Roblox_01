#pragma once

struct Config {
    bool EspEnabled = true;
    bool BoxEsp = true;
    bool Snaplines = false;
    bool NameEsp = true;
    bool HealthBar = true;
    bool TeamCheck = true;
    
    float BoxColor[3] = {1.0f, 0.0f, 0.0f};
    float SnaplineColor[3] = {1.0f, 1.0f, 1.0f};
};

extern Config cfg;
