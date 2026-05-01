#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_android.h"
//#include "imgui/fonts/GoogleSans.h"

#include "Unity/Quaternion.hpp"
#include "Unity/Vector2.hpp"
#include "Unity/Vector3.hpp"
#include "Unity/Rect.h"
#include "Unity/Color.h"
#include "Unity/Unity.h"

#include "ByNameModding/Tools.h"
#include "ByNameModding/fake_dlfcn.h"
#include "ByNameModding/Il2Cpp.h"

#include <Substrate/SubstrateHook.h>
#include <Substrate/CydiaSubstrate.h>

#include "Dobby/dobby.h"
#include "Bools.h"

#define libName OBFUSCATE("libil2cpp.so")

static vector<void*> players;
static vector<void*> target_players;

Vector3 (*get_forward)(void *player);
bool (*get_activeSelf)(void* player);
void (*SetResolution)(int width, int height, bool fullscreen);
void *(*get_transform)(void *instance);
Vector3 (*get_position)(void *instance);
void (*set_position)(void* instance, Vector3 position);
void (*set_rotation)(void* instance, Quaternion position);
void (*set_localScale)(void *transform, Vector3);

Vector3 (*WorldToScreen)(void *camera, Vector3 position);
void *(*get_main)();

Vector3 getPosition(void *transform) {
     return get_position(get_transform(transform)); 
} 

bool playerFind(void *player) {
    if (player != NULL) {
        for (int i = 0; i < players.size(); i++) {
            if (player == players[i]) return true;
        }
    }
    return false;
}

bool playerFindAim(void *player) {
    if (player != NULL) {
		for (int i = 0; i < target_players.size(); i++) {
            if (player == target_players[i]) return true;
		}
    }
    return false;
}

void *Enemy = NULL;
void *My = NULL;
void *PlayerCamera = NULL;
void *PlayerCamera2 = NULL;

float MaxAngle = 50;

void SetAim() {
    void* MyCurrentPlayer = My;
    void* closestEnemy = nullptr;
    float closestDistance = FLT_MAX; // Inicializa com um valor grande
    float maxAimAngle = MaxAngle; // Ângulo máximo para mirar

    if (MyCurrentPlayer != nullptr) {
        for (int i = 0; i < target_players.size(); i++) {
            auto Player = target_players[i];
            if (Player != nullptr) {
				
				void* GameObject = *(void**)((uint64_t)Player + 0x1C);
                if (GameObject != nullptr && get_activeSelf(GameObject)) {
                    void*  camera = get_main();
                    Vector3 enemypos = get_position(get_transform(Player));
                    Vector3 mypos = get_position(get_transform(camera));
                    Vector3 adjustedTarget = enemypos + Vector3(0, 0.45f, 0);
                    Vector3 direction = adjustedTarget - mypos;
                    float distance = Vector3::Magnitude(direction);

                    // Calcular o ângulo entre a direção da câmera e a direção do inimigo
                    float angle = Vector3::Angle(direction, get_forward(get_transform(camera))) * 100;

                    if (distance < closestDistance && angle <= maxAimAngle) {
                        closestDistance = distance;
                        closestEnemy = Player;
                    }
                }
            }
        }
    }

    if (closestEnemy != nullptr && MyCurrentPlayer != nullptr) {
        void* camera = get_main();
        Vector3 enemypos = get_position(get_transform(closestEnemy));
        Vector3 mypos = get_position(get_transform(camera));
        Vector3 adjustedTarget = enemypos + Vector3(0, 1.60f, 0);
        Vector3 direction = adjustedTarget - mypos;
        Quaternion RotationTarget = Quaternion::LookRotation(direction, Vector3(0, 1, 0));

        set_rotation(get_transform(My), RotationTarget);
        set_rotation(get_transform(camera), RotationTarget);
		
    }
}

void (*old_Player_Update)(...);
void Player_Update(void *player) {
    if (player != NULL) {
		void *CCDrivenController = *(void**)((uint64_t)player + 0x10);
        if (CCDrivenController != NULL) {
        void *GameObject = *(void**)((uint64_t)player + 0x1C);
        if (GameObject != NULL) {
		
            if (get_activeSelf(GameObject)) {
                Enemy = player;
            } else {
                My = player;
            }
			
			if (Speed > 5) {
            *(float *) ((uint32_t) CCDrivenController + 0x24) = Speed;
			*(float *) ((uint32_t) CCDrivenController + 0x28) = Speed;
			*(float *) ((uint32_t) CCDrivenController + 0x2C) = Speed;
			} 
			
			if (Jump) {
            *(float *) ((uint32_t) CCDrivenController + 0x44) = Jump;
			} else {
			*(float *) ((uint32_t) CCDrivenController + 0x48) = 0.07999999821;
			}
			
			if (Gravity) {
            *(float *) ((uint32_t) CCDrivenController + 0x70) = Gravity;
			} else {
			*(float *) ((uint32_t) CCDrivenController + 0x48) = 20;
			}
			
            if (Telekill) {
                Vector3 enemypos = get_position(get_transform(Enemy));
                set_position(get_transform(My), Vector3(enemypos.X, enemypos.Y, enemypos.Z));
            }
			
			if(PlayerSize) {
            set_localScale(get_transform(Enemy), Vector3(PlayerSize, PlayerSize, PlayerSize));
            }
            
            if (Aimbot) {
                SetAim();
            }
            
            if (!playerFind(Enemy)) players.push_back(Enemy);              
            if (!playerFindAim(player)) target_players.push_back(player);    
			}
        }
    }
    return old_Player_Update(player);
}

void (*old_Player_OnDestroy)(...);
void Player_OnDestroy(void *player) {
    if (player != NULL) {
        old_Player_OnDestroy(player);
        players.clear();   
        target_players.clear();   
    }
}
int (*old_CheckMoney)(void *instance);
int CheckMoney(void *instance) {
    if (instance != NULL && FreeCraft) {
        return 999999999;
    }
    return old_CheckMoney(instance);
}

bool (*old_IsNoAds)(void *instance);
bool IsNoAds(void *instance) {
    if (instance != NULL && NoAds) {
        return true;
    }
    return old_IsNoAds(instance);
}

void DrawESP(ImDrawList* draw, int screenWidth, int screenHeight) {
    if (!isLibLoaded) {
        SetResolution(screenWidth, screenHeight, true);
    }

    void* camera = get_main();
    if (camera != NULL) {
        for (int i = 0; i < players.size(); i++) {
            auto Player = players[i];
            if (Player != NULL) {
                Vector3 position = get_position(get_transform(Player));
                Vector3 ppos = WorldToScreen(camera, position);
                Vector3 ppos2 = WorldToScreen(camera, Vector3(position.X, position.Y + 1.70, position.Z));
                if (ppos.Z < 0)
                    continue;

                if (isESPLine) {
                    draw->AddLine(ImVec2(screenWidth / 2, 0), ImVec2(ppos2.X, screenHeight - ppos2.Y), IM_COL32(0, 255, 0, 255), 1);
                }
                if (isESPBox) {
                    draw->AddRect(
                        ImVec2(ppos.X + (((screenHeight - ppos2.Y) - (screenHeight - ppos.Y)) / 4), screenHeight - ppos2.Y),
                        ImVec2(ppos.X - (((screenHeight - ppos2.Y) - (screenHeight - ppos.Y)) / 4), screenHeight - ppos.Y),
                        ImColor(0, 255, 0, 255), 1, 0, 1);

                    draw->AddRectFilled(
                        ImVec2(ppos.X + (((screenHeight - ppos2.Y) - (screenHeight - ppos.Y)) / 4), screenHeight - ppos2.Y),
                        ImVec2(ppos.X - (((screenHeight - ppos2.Y) - (screenHeight - ppos.Y)) / 4), screenHeight - ppos.Y),
                        IM_COL32(0, 255, 0, 70));
                }
    if (Aimbot) {
    ImVec2 center(screenWidth / 2, screenHeight / 2); // Coordenadas do centro do círculo
 
 
    float radius = MaxAngle * 3; // Raio do círculo

    draw->AddCircle(center, radius, IM_COL32(255, 255, 255, 255), 32, 1.0f); // Desenha o círculo
}

            }
        }
    }
}
  
EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface);
EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    
    eglQuerySurface(dpy, surface, EGL_WIDTH, &glWidth);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &glHeight);
      
    if (glWidth <= 0 || glHeight <= 0) {
        return eglSwapBuffers(dpy, surface);
    }
    
    if (!g_Initialized) {
        ImGui::CreateContext();
        ImGuiStyle* style = &ImGui::GetStyle();
        ImGui::StyleColorsDark();
        
        style->WindowPadding = ImVec2(5, 5);
        style->WindowRounding = 2.0f;
        style->WindowBorderSize = 0.0f;
        style->FramePadding = ImVec2(2, 2);
        style->FrameRounding = 2.0f;
        style->ItemInnerSpacing = ImVec2(8, 6);
        style->IndentSpacing = 10.0f;
        style->ScrollbarSize = 5.0f;
        style->ScrollbarRounding = 5.0f;
        style->GrabMinSize = 5.0f;
        style->GrabRounding = 3.0f;
        style->ScaleAllSizes(1.0f);
        style->ScrollbarSize /= 1;
        
        ImGuiIO* io = &ImGui::GetIO();
        io->IniFilename = nullptr;

        ImGui_ImplOpenGL3_Init("#version 300 es");
        
        ImFontConfig font_cfg;
        io->Fonts->AddFontFromMemoryCompressedTTF(GoogleSans_compressed_data, GoogleSans_compressed_size, 20.0f, &font_cfg);            
       
        g_Initialized = true;
    }
    
    ImGuiIO* io = &ImGui::GetIO();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(glWidth, glHeight);
    ImGui::NewFrame();
    
    DrawESP(ImGui::GetBackgroundDrawList(), glWidth, glHeight);     
    
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    
    return old_eglSwapBuffers(dpy, surface);
}

void *hack_thread(void *) {  
    ProcMap il2cppMap;
    do {
       il2cppMap = KittyMemory::getLibraryMap(libName);
       sleep(1);
    } while (!il2cppMap.isValid());
      
	while (!m_EGL) {
        m_EGL = dlopen("libEGL.so", RTLD_NOW);
        sleep(1);
    }
	
	Il2CppAttach();
	sleep(5);  
    
    DobbyHook((void *) dlsym(m_EGL, OBFUSCATE("eglSwapBuffers")), (void *) eglSwapBuffers, (void **) &old_eglSwapBuffers);
	  
	// Camera.get_main();
    get_main = (void *(*)()) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Camera", "get_main",0);
	// Camera.WorldToScreenPoint();
    WorldToScreen = (Vector3 (*)(void *, Vector3)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Camera", "WorldToScreenPoint", 1);
	// Component.get_transform()
    get_transform = (void *(*)(void *)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Component", "get_transform", 0);
	// Transform.get_position();
    get_position = (Vector3 (*)(void *)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Transform", "get_position", 0);
	
	set_position = (void(*)(void *, Vector3)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Transform", "set_position", 1);
	
	set_rotation = (void(*)(void *, Quaternion)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Transform", "set_rotation", 1);
	
	set_localScale = (void(*)(void *, Vector3)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Transform", "set_localScale", 1);
	
	get_forward = (Vector3 (*)(void *)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Transform", "get_forward", 0);
	
    // Screen.SetResolution();
	SetResolution = (void (*)(int, int, bool)) (uintptr_t) Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Screen", "SetResolution", 0);
    
	MSHookFunction((void *)getAbsoluteAddress("libil2cpp.so", 0x692F94), (void *)Player_Update, (void **)&old_Player_Update);
	
	MSHookFunction((void *)getAbsoluteAddress("libil2cpp.so", 0x689984), (void *)Player_OnDestroy, (void **)&old_Player_OnDestroy);
	
	MSHookFunction((void *)getAbsoluteAddress("libil2cpp.so", 0x5FAADC), (void *)CheckMoney, (void **)&old_CheckMoney);
	
	get_activeSelf = (bool(*)(void *))getAbsoluteAddress("libil2cpp.so", 0x19DA39C);
	
	isLibLoaded = true;
	
    return NULL;
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, NULL, hack_thread, NULL);
}
