#ifndef PROSYSTEM_SDL_INPUT_H
#define PROSYSTEM_SDL_INPUT_H

#include <SDL3/SDL.h>
#include <string>

// Assignable actions on the Hotkeys tab
enum Hotkey {
    HK_CONSOLE_RESET,
    HK_CONSOLE_SELECT,
    HK_RESET_GAME,
    HK_PAUSE,
    HK_OPEN,
    HK_SAVE,
    HK_LOAD,
    HK_SLOT,
    HK_FULLSCREEN,
    HK_SCREENSHOT,
    HK_COUNT
};

// Lifecycle & Init
void Input_Init(const std::string& configDir);
void Input_Shutdown();

// Device hotplugging & enumeration
void Input_EnumerateConnectedGamepads();
void Input_HandleDeviceEvent(const SDL_Event& event);

// INI file persistence & hot-reload check
void Input_LoadControls();
void Input_CheckAutoReload();

// Controls screen
void Input_OpenConfig();
bool Input_IsConfigActive();
bool Input_HandleConfigEvent(const SDL_Event& event);
void Input_RenderConfigModal(SDL_Renderer* renderer);

// The action a key or gamepad button press is assigned to, or HK_COUNT
Hotkey Input_HotkeyFromEvent(const SDL_Event& event);
// Name of the key assigned to an action, empty if none
const char* Input_HotkeyName(Hotkey key);

// Frame polling: fills ProSystem input[17] buffer
void Input_Poll(unsigned char input[17], bool leftDiffA, bool rightDiffA);

#endif // PROSYSTEM_SDL_INPUT_H
