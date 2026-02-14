#pragma once
#include "../memory/Memory.h"
#include "../math/Vector.h"
#include "offsets.h" 

#include <vector>
#include <string>

class Roblox {
private:
    Memory mem;
    uintptr_t BaseAddress = 0;
    
public:
    Roblox();
    bool Attach();

    // Game Objects
    uintptr_t GetDataModel();
    uintptr_t GetWorkspace();
    uintptr_t GetPlayersService();
    uintptr_t GetCamera();
    uintptr_t GetLocalPlayer();
    
    // Logic
    void Update(); 
    
    // Helpers
    std::vector<uintptr_t> GetPlayers();
    Vector3 GetPartPosition(uintptr_t partAddr);
    
    // New: Get specific part of a character
    uintptr_t GetCharacterPart(uintptr_t character, const std::string& partName);
    
    Memory& GetMemory() { return mem; }

    bool WorldToScreen(Vector3 worldPos, Vector2& screenPos);
    
    int Width = 0;
    int Height = 0;
};
