#include <cstddef>
#include <iostream>
#include <iterator>
#include "raylib.h"
#include "rlimgui/rlImGui.h"
#include "imgui.h"
#include <cstdio>
#include <vector>
#include <format>
#include <raymath.h>
#include <algorithm>


#include "planets.h"

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION            330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION            100
#endif


#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <unordered_set>

#define TARGET_FPS 60

using namespace std;

static int samples = 1;
static int maxSteps = 2000;
static float hitPrecision = 0.001;
static bool orbitalCamera = false;
static float bhMass = 0.86f;
static float deformationBias = 0.03f;
static bool bhEnabled = true;
static float accumulatedTime = 0.0f;

int main() {
    ChangeDirectory(GetApplicationDirectory());

    SetTraceLogLevel(LOG_WARNING);

    //------raylib init--------------

    //SetConfigFlags(FLAG_MSAA_4X_HINT);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetConfigFlags(FLAG_WINDOW_TOPMOST);

    int screenW = 1600, screenH = 1200;
    InitWindow(screenW, screenH, "Basic 3D Scene");

    Vector2 resolution = {800, 600};

    Camera3D camera = { 0 };
    

    SetTargetFPS(TARGET_FPS);

    rlImGuiSetup(true);

    vector<GameObject> objects;

    auto sceneSetup = [&] {
        camera.position = (Vector3){ 10.0f, 10.0f, 170.0f }; 
        camera.target   = (Vector3){ 0.0f, 2.0f, 0.0f };
        camera.up       = (Vector3){ 0.0f, 1.0f, 0.0f };
        camera.fovy     = 70.0f;
        camera.projection     = CAMERA_PERSPECTIVE;
        orbitalCamera = false;
        objects.clear();

        //objects.emplace_back("resources/models/church/church.obj", "resources/models/church/church_diffuse.png", Vector3({0.0f,0.0f,20.0f}), 1.0f);
        
    };

    sceneSetup();
    

    // simulation params
    bool paused = false;
    float timeScale = 1.0f;
    int physicsSubsteps = 5;
    double deltaTime = GetFrameTime();
    Vector3 gravity = Vector3({0, -2.81, 0});

    bool shaderLoaded = false;
    Vector2 screenSize = { (float)screenW, (float)screenH };

    Shader shader = {0};
    string shaderFilePath = "resources/shaders/basic.fs";
    long shaderLastModified = GetFileModTime(shaderFilePath.data());
    bool shaderHotReloading = true;

    auto setShaderParam = [&](const char* paramName, const void* value, int type) {
        int loc = GetShaderLocation(shader, paramName);
        if (loc < 0) return;
        SetShaderValue(shader, loc, value, type);
    };

    auto reloadShader = [&]() {
        if (shader.id != 0) UnloadShader(shader);
        shader = LoadShader(0, TextFormat(shaderFilePath.data(), GLSL_VERSION));

        
        setShaderParam("screenSize", &resolution, SHADER_UNIFORM_VEC2);
        setShaderParam("cameraPosition", &camera.position, SHADER_UNIFORM_VEC3);
        setShaderParam("cameraTarget", &camera.target, SHADER_UNIFORM_VEC3);

        setShaderParam("samples", &samples, SHADER_UNIFORM_INT);
        setShaderParam("maxSteps", &maxSteps, SHADER_UNIFORM_INT);
        setShaderParam("hitPrecision", &hitPrecision, SHADER_UNIFORM_FLOAT);
        float massForShader = bhMass * 1e27f;
        setShaderParam("bhMass", &massForShader, SHADER_UNIFORM_FLOAT);
        setShaderParam("deformationBias", &deformationBias, SHADER_UNIFORM_FLOAT);
        int bhEnabledInt = bhEnabled ? 1 : 0;
        setShaderParam("bhEnabled", &bhEnabledInt, SHADER_UNIFORM_INT);
        cout << "Shader reloaded" << endl;
    };
    reloadShader();


    RenderTexture2D renderTexture = LoadRenderTexture(resolution.x, resolution.y);
    

    while (!WindowShouldClose()) {

        if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){
            UpdateCamera(&camera, CAMERA_FREE);
        }

        if(orbitalCamera){
            UpdateCamera(&camera, CAMERA_ORBITAL);
        }

        deltaTime = GetFrameTime() * timeScale;
        accumulatedTime += deltaTime;
        //--------------Physics steps-----------------

        if(!paused){
            setShaderParam("time", &accumulatedTime, SHADER_UNIFORM_FLOAT);
        }

        //-------------------------------------------

        //-----

        //si la date de modification du fichier a change on recharge le shader 
        long currentModTime = GetFileModTime(shaderFilePath.data());
        if( shaderHotReloading && (currentModTime != shaderLastModified)){
            shaderLastModified = currentModTime;
            reloadShader();
        }

        BeginTextureMode(renderTexture);
        ClearBackground(GRAY);
        
        //--------------- Draw Objects ----------------------

        setShaderParam("cameraPosition", &camera.position, SHADER_UNIFORM_VEC3);
        setShaderParam("cameraTarget", &camera.target, SHADER_UNIFORM_VEC3);

        

        if(IsWindowResized()){
            screenW = GetScreenWidth();
            screenH = GetScreenHeight();
            screenSize = { (float)screenW, (float)screenH };
            setShaderParam("screenSize", &resolution, SHADER_UNIFORM_VEC2);
        }

        if(shader.id != 0){
            BeginShaderMode(shader);
                DrawRectangle(0, 0, resolution.x,  resolution.y, WHITE);

                
            EndShaderMode();
            shaderLoaded = true;
        }else{
            shaderLoaded = false;
        }
        

        DrawFPS(10, 10);

        DrawGrid(100, 1.0);

        EndTextureMode();

        BeginDrawing();

            DrawTexturePro(
                renderTexture.texture,
                {0,0, (float) resolution.x, -(float) resolution.y}, //signe moins obligatoire si image a l'envers
                {0,0, (float) screenW, (float) screenH},
                {0,0},
                0,
                WHITE
            );

        
        //---------------------- IMGUI

        rlImGuiBegin();
        ImGui::Begin("Debug");

            ImGui::Text("debug window");

            //ImGui::Checkbox("Pause simulation", &paused);
            ImGui::SliderFloat("Time Scale", &timeScale, 0.5f, 2.0f, "%.2f");
            
            if (ImGui::InputFloat("Black Hole Mass", &bhMass, 0.01f, 0.1f, "%.3f")) {
                float massForShader = bhMass * 1e27f;
                setShaderParam("bhMass", &massForShader, SHADER_UNIFORM_FLOAT);
            }

            
            if (ImGui::InputFloat("Deformation Bias", &deformationBias, 0.01f, 0.1f, "%.4f")) {
                setShaderParam("deformationBias", &deformationBias, SHADER_UNIFORM_FLOAT);
            }

            
            if (ImGui::Checkbox("Black Hole Enabled", &bhEnabled)) {
                int bhEnabledInt = bhEnabled ? 1 : 0;
                setShaderParam("bhEnabled", &bhEnabledInt, SHADER_UNIFORM_INT);
            }

            
            if (ImGui::Checkbox("Orbital Camera", &orbitalCamera)) {
                camera.target = {0.0,2.0,0.0};
            }

            //ImGui::SliderFloat("Time scale", &timeScale, 0.01f, 10.0f);

            static const struct { int x, y; } resolutions[] = {
                {160, 120},
                {320, 240},
                {640, 480},
                {800, 600},
                {1024, 768},
                {1152, 864},
                {2048, 1536}
            };
            static int currentRes = 3; 

            if (ImGui::BeginCombo("Resolution Preset", std::format("{} x {}", resolutions[currentRes].x, resolutions[currentRes].y).c_str())) {
                for (int i = 0; i < IM_ARRAYSIZE(resolutions); ++i) {
                    bool isSelected = (i == currentRes);
                    std::string resLabel = std::format("{} x {}", resolutions[i].x, resolutions[i].y);
                    if (ImGui::Selectable(resLabel.c_str(), isSelected)) {
                        if (currentRes != i) {
                            currentRes = i;
                            resolution.x = (float)resolutions[i].x;
                            resolution.y = (float)resolutions[i].y;
                            UnloadRenderTexture(renderTexture);
                            renderTexture = LoadRenderTexture(resolution.x, resolution.y);
                            setShaderParam("screenSize", &resolution, SHADER_UNIFORM_VEC2);
                        }
                    }
                    if (isSelected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            //ImGui::Text("Current: %dx%d", (int)resolution.x, (int)resolution.y);

            if (ImGui::InputInt("Samples", &samples)) {
                setShaderParam("samples", &samples, SHADER_UNIFORM_INT);
            }
            if (ImGui::InputInt("Max Steps", &maxSteps, 10, 100)) {
                setShaderParam("maxSteps", &maxSteps, SHADER_UNIFORM_INT);
            }


            if (ImGui::InputFloat("Hit detection threshold", &hitPrecision, 0.0001, 0.001, "%.5f")) {
                setShaderParam("hitPrecision", &hitPrecision, SHADER_UNIFORM_FLOAT);
            }
            
            if(ImGui::Button("Reload Shader")){
                reloadShader();
            }
            ImVec4 color = shaderLoaded ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0, 0, 1);
            ImGui::TextColored(color, shaderLoaded ? "Shader Loaded" : "Shader Not Loaded");

            ImGui::Checkbox("Shader auto reload", &shaderHotReloading);

            if(ImGui::Button("Reset Scene")){
                sceneSetup();
            }

            ImGui::Text(std::format("Frame Time {:.6f}", deltaTime).c_str());


        ImGui::End();
        rlImGuiEnd();

        EndDrawing();
    }





    CloseWindow();
    return 0;
}
