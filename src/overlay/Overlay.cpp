#include "Overlay.h"
#include "../imgui/imgui.h" 
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <iostream>

extern Config cfg;

Overlay::Overlay(Roblox& gameInstance) : game(gameInstance) {}

Overlay::~Overlay() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

bool Overlay::Init() {
    if (!glfwInit()) return false;
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    
    glfwWindowHint(GLFW_FLOATING, GL_TRUE);
    glfwWindowHint(GLFW_DECORATED, GL_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GL_TRUE);
    
    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    width = mode->width;
    height = mode->height;
    game.Width = width;
    game.Height = height;

    window = glfwCreateWindow(width, height, "Roblox ESP", NULL, NULL);
    if (!window) return false;
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); 

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 150");
    
    return true;
}

void Overlay::Loop() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        static bool showMenu = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Insert)) showMenu = !showMenu;
        
        if (showMenu) DrawMenu();
        if (cfg.EspEnabled) DrawESP();
        
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0, 0, 0, 0); 
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        
        glfwSwapBuffers(window);
    }
}

void Overlay::DrawMenu() {
    if (ImGui::Begin("Roblox External - Control Panel", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("ESP Configuration");
        ImGui::Separator();
        ImGui::Checkbox("Enabled", &cfg.EspEnabled);
        if (cfg.EspEnabled) {
            ImGui::Checkbox("Box", &cfg.BoxEsp);
            ImGui::SameLine(); ImGui::ColorEdit3("##Box", cfg.BoxColor, ImGuiColorEditFlags_NoInputs);
            ImGui::Checkbox("Snaplines", &cfg.Snaplines);
            ImGui::Checkbox("Names", &cfg.NameEsp);
            ImGui::Checkbox("Health Bar", &cfg.HealthBar);
        }
        ImGui::End();
    }
}

void Overlay::DrawESP() {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    
    uintptr_t localPlayer = game.GetLocalPlayer();
    std::vector<uintptr_t> players = game.GetPlayers();
    
    for (uintptr_t player : players) {
        if (player == localPlayer) continue;
        
        uintptr_t character = game.mem.Read<uintptr_t>(player + offsets::Player::Character);
        if (!character) continue;
        
        // Find Head or RootPart
        uintptr_t head = game.GetCharacterPart(character, "Head");
        if (!head) continue;
        
        Vector3 headPos = game.GetPartPosition(head);
        
        Vector2 headScreen;
        if (game.WorldToScreen(headPos, headScreen)) {
            // Box Calc
            // Simplistic scale based on arbitrary distance or just fixed
            // Ideally: float dist = (headPos - camPos).Magnitude(); float height = 1000.0f / dist;
            float h = 100.0f; // Placeholder
            float w = h / 2.0f;
            
            ImVec2 tl(headScreen.x - w/2, headScreen.y - h/2);
            ImVec2 br(headScreen.x + w/2, headScreen.y + h/2);
            
            if (cfg.BoxEsp) {
                draw->AddRect(tl, br, ImGui::ColorConvertFloat4ToU32(ImVec4(cfg.BoxColor[0], cfg.BoxColor[1], cfg.BoxColor[2], 1.0f)));
            }
            
            if (cfg.Snaplines) {
                draw->AddLine(ImVec2(width/2, height), ImVec2(headScreen.x, headScreen.y), ImGui::ColorConvertFloat4ToU32(ImVec4(cfg.SnaplineColor[0], cfg.SnaplineColor[1], cfg.SnaplineColor[2], 1.0f)));
            }
            
            if (cfg.HealthBar) {
                uintptr_t humanoid = game.GetCharacterPart(character, "Humanoid");
                if (humanoid) {
                    float health = game.mem.Read<float>(humanoid + offsets::Humanoid::Health);
                    float maxHealth = game.mem.Read<float>(humanoid + offsets::Humanoid::MaxHealth);
                    
                    if (maxHealth > 0) {
                        float pct = health / maxHealth;
                        float barH = h * pct;
                        
                        // Draw Background
                        draw->AddRectFilled(ImVec2(tl.x - 6, tl.y), ImVec2(tl.x - 2, br.y), IM_COL32(0,0,0,255));
                        // Draw Health
                        draw->AddRectFilled(ImVec2(tl.x - 5, br.y - barH), ImVec2(tl.x - 3, br.y), IM_COL32(0, 255, 0, 255));
                    }
                }
            }
            
            if (cfg.NameEsp) {
                char buf[32];
                sprintf(buf, "Player");
                draw->AddText(ImVec2(headScreen.x, headScreen.y - h/2 - 15), IM_COL32(255, 255, 255, 255), buf);
            }
        }
    }
}
