#include "Roblox.h"
#include <cmath>
#include <iostream>

std::string ReadString(Memory& mem, uintptr_t address) {
    // Roblox string implementation (generic C++ std::string often):
    // [buffer_ptr] [size] [capacity]  (24 bytes)
    // OR [char[16]] ...
    
    // It seems Roblox uses a pointer for long strings and inline for short.
    // offsets.h: Instance::Name = 0xB0.
    
    // Let's safe read 8 bytes at 0xB0.
    uintptr_t ptrOrHeader = mem.Read<uintptr_t>(address);
    if (!ptrOrHeader) return "";

    // For now, let's try to read it as a pointer. 
    // If it's a pointer to valid memory, Great.
    // Note: If it's short string (inline), 0xB0 contains the characters.
    
    // Let's read 16 bytes from 0xB0.
    char buffer[32];
    mach_msg_type_number_t size = 32;
    if (mach_vm_read_overwrite(mem.Task, address, 32, (mach_vm_address_t)buffer, &size) != KERN_SUCCESS) {
        return "";
    }
    
    // Check if the first byte is a pointer?
    // It's hard to distinguish.
    // However, usually there is a length field at offset +0x10.
    uint64_t len = *(uint64_t*)(buffer + 0x10);
    
    if (len > 15 && len < 1000) {
        // It's likely a long string, pointing to buffer.
        uintptr_t strPtr = *(uintptr_t*)buffer;
        char strBuf[128];
        size = len > 127 ? 127 : len;
        if (mach_vm_read_overwrite(mem.Task, strPtr, size, (mach_vm_address_t)strBuf, &size) == KERN_SUCCESS) {
            strBuf[size] = 0;
            return std::string(strBuf);
        }
    } else if (len <= 15) {
        // Inline string
        buffer[len] = 0;
        return std::string(buffer);
    }
    
    // Fallback: Just read the pointer as if it is a c-string
    return "";
}

Roblox::Roblox() {}

bool Roblox::Attach() {
    if (!mem.Attach("RobloxPlayer")) {
        return mem.Attach("Roblox");
    }
    BaseAddress = mem.GetModuleBase("RobloxPlayer");
    return BaseAddress != 0;
}

uintptr_t Roblox::GetDataModel() {
    uintptr_t fakeDM = mem.Read<uintptr_t>(BaseAddress + offsets::FakeDataModel::Pointer);
    if (!fakeDM) return 0;
    return mem.Read<uintptr_t>(fakeDM + offsets::FakeDataModel::RealDataModel);
}

uintptr_t Roblox::GetWorkspace() {
    uintptr_t dm = GetDataModel();
    if (!dm) return 0;
    return mem.Read<uintptr_t>(dm + offsets::DataModel::Workspace);
}

uintptr_t Roblox::GetCamera() {
    uintptr_t workspace = GetWorkspace();
    if (!workspace) return 0;
    return mem.Read<uintptr_t>(workspace + offsets::Workspace::CurrentCamera);
}

std::vector<uintptr_t> Roblox::GetPlayers() {
    std::vector<uintptr_t> players;
    uintptr_t dm = GetDataModel();
    if (!dm) return players;

    uintptr_t childrenStart = mem.Read<uintptr_t>(dm + offsets::Instance::ChildrenStart);
    if (!childrenStart) return players;
    
    // Scan first 20 children to find Players Service
    uintptr_t playersService = 0;
    
    for (int i=0; i<30; i++) {
        uintptr_t child = mem.Read<uintptr_t>(childrenStart + i*16);
        if (!child) continue;
        
        uintptr_t namePtr = child + offsets::Instance::Name;
        std::string name = ReadString(mem, namePtr);
        if (name == "Players") {
            playersService = child;
            break;
        }
    }
    
    if (!playersService) return players;
    
    // Iterate Players children
    uintptr_t pStart = mem.Read<uintptr_t>(playersService + offsets::Instance::ChildrenStart);
    // Rough end estimate or use size
    // For safety, let's iterate until null or 60 players
    
    for (int i=0; i<64; i++) {
        uintptr_t p = mem.Read<uintptr_t>(pStart + i*16);
        if (!p) break;
        players.push_back(p);
    }
    
    return players;
}

uintptr_t Roblox::GetLocalPlayer() {
    // If we haven't found Players service yet, we can't.
    // But offsets.h says Players::LocalPlayer = 0x130.
    // This assumes we HAVE the Players service address.
    
    // Reuse finding player service logic?
    // Let's just do it again or cache it.
    std::vector<uintptr_t> p = GetPlayers(); // This finds service internally but discards it.
    // Optimally, cache PlayersService.
    
    // For now, scan again.
    uintptr_t dm = GetDataModel();
    if (!dm) return 0;
    uintptr_t childrenStart = mem.Read<uintptr_t>(dm + offsets::Instance::ChildrenStart);
    
    for (int i=0; i<30; i++) {
        uintptr_t child = mem.Read<uintptr_t>(childrenStart + i*16);
        if (!child) continue;
        std::string name = ReadString(mem, child + offsets::Instance::Name);
        if (name == "Players") {
             return mem.Read<uintptr_t>(child + offsets::Players::LocalPlayer);
        }
    }
    return 0;
}

uintptr_t Roblox::GetCharacterPart(uintptr_t character, const std::string& partName) {
    if (!character) return 0;
    uintptr_t childrenStart = mem.Read<uintptr_t>(character + offsets::Instance::ChildrenStart);
    if (!childrenStart) return 0;
    
    for (int i=0; i<100; i++) { // Max 100 children in char
        uintptr_t child = mem.Read<uintptr_t>(childrenStart + i*16);
        if (!child) break; // Or continue?
        
        std::string name = ReadString(mem, child + offsets::Instance::Name);
        if (name == partName) {
            return child;
        }
    }
    return 0;
}

Vector3 Roblox::GetPartPosition(uintptr_t partAddr) {
    if (!partAddr) return {0,0,0};
    uintptr_t primitive = mem.Read<uintptr_t>(partAddr + offsets::BasePart::Primitive);
    if (!primitive) return {0,0,0};
    return mem.Read<Vector3>(primitive + offsets::Primitive::Position);
}

bool Roblox::WorldToScreen(Vector3 worldPos, Vector2& screenPos) {
    uintptr_t visualEngine = mem.Read<uintptr_t>(BaseAddress + offsets::VisualEngine::Pointer);
    if (!visualEngine) return false;
    
    // ViewMatrix
    Matrix4 mat = mem.Read<Matrix4>(visualEngine + offsets::VisualEngine::ViewMatrix);
    
    float w = mat.data[3] * worldPos.x + mat.data[7] * worldPos.y + mat.data[11] * worldPos.z + mat.data[15];
    if (w < 0.01f) return false;
    
    float x = mat.data[0] * worldPos.x + mat.data[4] * worldPos.y + mat.data[8] * worldPos.z + mat.data[12];
    float y = mat.data[1] * worldPos.x + mat.data[5] * worldPos.y + mat.data[9] * worldPos.z + mat.data[13];
    
    float ndc_x = x / w;
    float ndc_y = y / w;
    
    screenPos.x = (Width / 2.0f) * (ndc_x + 1.0f);
    screenPos.y = (Height / 2.0f) * (1.0f - ndc_y);
    return true;
}
