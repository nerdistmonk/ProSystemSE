#include "Input.h"

#include <fstream>
#include <filesystem>
#include <cstring>

namespace fs = std::filesystem;

constexpr int16_t JOYSTICK_DEADZONE = 8000;

namespace {

struct Binding {
    const char* iniName;
    const char* label;
    SDL_Scancode defKey;
    SDL_GamepadButton defButton;
    SDL_Scancode key = SDL_SCANCODE_UNKNOWN;
    SDL_GamepadButton button = SDL_GAMEPAD_BUTTON_INVALID;
};

enum { TAB_P1, TAB_P2, TAB_HOTKEYS, TAB_COUNT };
enum { ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT, ACT_FIRE1, ACT_FIRE2, ACT_COUNT };

Binding g_p1[ACT_COUNT] = {
    { "UP", "Up", SDL_SCANCODE_W, SDL_GAMEPAD_BUTTON_DPAD_UP },
    { "DOWN", "Down", SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
    { "LEFT", "Left", SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_DPAD_LEFT },
    { "RIGHT", "Right", SDL_SCANCODE_D, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
    { "BTN1", "Fire 1", SDL_SCANCODE_E, SDL_GAMEPAD_BUTTON_SOUTH },
    { "BTN2", "Fire 2", SDL_SCANCODE_Q, SDL_GAMEPAD_BUTTON_WEST },
};

Binding g_p2[ACT_COUNT] = {
    { "UP", "Up", SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP },
    { "DOWN", "Down", SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
    { "LEFT", "Left", SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT },
    { "RIGHT", "Right", SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
    { "BTN1", "Fire 1", SDL_SCANCODE_N, SDL_GAMEPAD_BUTTON_SOUTH },
    { "BTN2", "Fire 2", SDL_SCANCODE_M, SDL_GAMEPAD_BUTTON_WEST },
};

Binding g_hotkeys[HK_COUNT] = {
    { "CONSOLE_RESET", "Console Reset", SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_START },
    { "CONSOLE_SELECT", "Console Select", SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_BACK },
    { "RESET_GAME", "Restart Game", SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_INVALID },
    { "PAUSE", "Pause", SDL_SCANCODE_P, SDL_GAMEPAD_BUTTON_INVALID },
    { "OPEN", "Open ROM", SDL_SCANCODE_O, SDL_GAMEPAD_BUTTON_INVALID },
    { "SAVE", "Quick Save", SDL_SCANCODE_F1, SDL_GAMEPAD_BUTTON_INVALID },
    { "LOAD", "Quick Load", SDL_SCANCODE_F5, SDL_GAMEPAD_BUTTON_INVALID },
    { "SLOT", "Next Slot", SDL_SCANCODE_F9, SDL_GAMEPAD_BUTTON_INVALID },
    { "FULLSCREEN", "Fullscreen", SDL_SCANCODE_F11, SDL_GAMEPAD_BUTTON_INVALID },
    { "SCREENSHOT", "Screenshot", SDL_SCANCODE_F12, SDL_GAMEPAD_BUTTON_INVALID },
};

struct Tab {
    const char* title;
    Binding* rows;
    int count;
    const char* keyFile;
    const char* padFile;
};

const Tab g_tabs[TAB_COUNT] = {
    { "Player 1", g_p1, ACT_COUNT, "keys_p1.ini", "joy_p1.ini" },
    { "Player 2", g_p2, ACT_COUNT, "keys_p2.ini", "joy_p2.ini" },
    { "Hotkeys", g_hotkeys, HK_COUNT, "hotkeys.ini", "joy_hotkeys.ini" },
};

std::string g_configDir;

SDL_Gamepad* g_gamepad1 = nullptr;
SDL_Gamepad* g_gamepad2 = nullptr;

// Controls screen state; row is the box waiting for input, or -1
struct {
    bool open = false;
    int tab = TAB_P1;
    int row = -1;
    bool pad = false;
} g_screen;

constexpr SDL_FRect PANEL = { 4, 14, 312, 194 };
constexpr SDL_FRect DEFAULTS_BUTTON = { 60, 191, 88, 12 };
constexpr SDL_FRect DONE_BUTTON = { 172, 191, 88, 12 };

SDL_FRect TabRect(int tab) {
    return { 12.0f + tab * 100.0f, 18, 96, 12 };
}

SDL_FRect BoxRect(int row, bool pad) {
    return { pad ? 226.0f : 138.0f, 46.0f + row * 12.0f, 86, 11 };
}

// A key does one thing. Pad 1 serves player 1 and the hotkeys; pad 2 only player 2.
void AssignKey(Binding& target, SDL_Scancode sc) {
    if (sc != SDL_SCANCODE_UNKNOWN) {
        for (const Tab& tab : g_tabs) {
            for (int i = 0; i < tab.count; ++i) {
                if (tab.rows[i].key == sc) tab.rows[i].key = SDL_SCANCODE_UNKNOWN;
            }
        }
    }
    target.key = sc;
}

void AssignButton(int tabIndex, Binding& target, SDL_GamepadButton button) {
    if (button != SDL_GAMEPAD_BUTTON_INVALID) {
        for (int t = 0; t < TAB_COUNT; ++t) {
            if ((t == TAB_P2) != (tabIndex == TAB_P2)) continue;
            for (int i = 0; i < g_tabs[t].count; ++i) {
                if (g_tabs[t].rows[i].button == button) g_tabs[t].rows[i].button = SDL_GAMEPAD_BUTTON_INVALID;
            }
        }
    }
    target.button = button;
}

void SaveControls() {
    for (const Tab& tab : g_tabs) {
        std::ofstream keys(g_configDir + "/" + tab.keyFile);
        std::ofstream pad(g_configDir + "/" + tab.padFile);
        for (int i = 0; i < tab.count; ++i) {
            const Binding& b = tab.rows[i];
            const char* keyName = SDL_GetScancodeName(b.key);
            const char* buttonName = SDL_GetGamepadStringForButton(b.button);
            keys << b.iniName << "=" << (b.key != SDL_SCANCODE_UNKNOWN && keyName[0] ? keyName : "none") << "\n";
            pad << b.iniName << "=" << (buttonName ? buttonName : "none") << "\n";
        }
    }
}

template <typename Apply>
void ReadIni(const std::string& path, const Tab& tab, Apply apply) {
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        auto pos = line.find('=');
        if (pos == std::string::npos) continue;
        std::string name = line.substr(0, pos);
        std::string value = line.substr(pos + 1);
        value.erase(value.find_last_not_of(" \n\r\t") + 1);
        if (value.empty()) continue;
        for (int i = 0; i < tab.count; ++i) {
            if (name == tab.rows[i].iniName) apply(tab.rows[i], value);
        }
    }
}

std::string KeyLabel(const Binding& b) {
    return b.key == SDL_SCANCODE_UNKNOWN ? "-" : SDL_GetScancodeName(b.key);
}

std::string ButtonLabel(const Binding& b) {
    switch (b.button) {
        case SDL_GAMEPAD_BUTTON_INVALID: return "-";
        case SDL_GAMEPAD_BUTTON_SOUTH: return "A";
        case SDL_GAMEPAD_BUTTON_EAST: return "B";
        case SDL_GAMEPAD_BUTTON_WEST: return "X";
        case SDL_GAMEPAD_BUTTON_NORTH: return "Y";
        case SDL_GAMEPAD_BUTTON_BACK: return "Back";
        case SDL_GAMEPAD_BUTTON_START: return "Start";
        case SDL_GAMEPAD_BUTTON_GUIDE: return "Guide";
        case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "L3";
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "R3";
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "LB";
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "RB";
        case SDL_GAMEPAD_BUTTON_DPAD_UP: return "D-Up";
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "D-Down";
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "D-Left";
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "D-Right";
        default: {
            const char* name = SDL_GetGamepadStringForButton(b.button);
            return name ? name : "?";
        }
    }
}

void HandleClick(float x, float y, bool clear) {
    const SDL_FPoint point = { x, y };
    const Tab& tab = g_tabs[g_screen.tab];
    g_screen.row = -1;

    for (int i = 0; i < tab.count; ++i) {
        for (bool pad : { false, true }) {
            SDL_FRect r = BoxRect(i, pad);
            if (!SDL_PointInRectFloat(&point, &r)) continue;
            if (clear) {
                if (pad) tab.rows[i].button = SDL_GAMEPAD_BUTTON_INVALID;
                else tab.rows[i].key = SDL_SCANCODE_UNKNOWN;
                SaveControls();
            } else {
                g_screen.row = i;
                g_screen.pad = pad;
            }
        }
    }
    if (clear) return;

    for (int t = 0; t < TAB_COUNT; ++t) {
        SDL_FRect r = TabRect(t);
        if (SDL_PointInRectFloat(&point, &r)) g_screen.tab = t;
    }
    if (SDL_PointInRectFloat(&point, &DEFAULTS_BUTTON)) {
        for (int i = 0; i < tab.count; ++i) {
            AssignKey(tab.rows[i], tab.rows[i].defKey);
            AssignButton(g_screen.tab, tab.rows[i], tab.rows[i].defButton);
        }
        SaveControls();
    }
    if (SDL_PointInRectFloat(&point, &DONE_BUTTON)) g_screen.open = false;
}

void Text(SDL_Renderer* renderer, float x, float y, const std::string& text, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDebugText(renderer, x, y, text.c_str());
}

void Box(SDL_Renderer* renderer, const SDL_FRect& rect, const std::string& label, bool highlight) {
    const Uint8 shade = highlight ? 90 : 45;
    SDL_SetRenderDrawColor(renderer, shade, shade, shade, 255);
    SDL_RenderFillRect(renderer, &rect);
    // The debug font is 8 pixels wide
    std::string shown = label.substr(0, static_cast<size_t>(rect.w) / 8);
    Text(renderer, rect.x + (rect.w - 8.0f * static_cast<float>(shown.size())) / 2, rect.y + 2, shown,
         highlight ? SDL_Color{ 255, 220, 0, 255 } : SDL_Color{ 220, 220, 220, 255 });
}

fs::file_time_type NewestControlsFile() {
    fs::file_time_type newest = fs::file_time_type::min();
    for (const Tab& tab : g_tabs) {
        for (const char* name : { tab.keyFile, tab.padFile }) {
            std::error_code ec;
            auto time = fs::last_write_time(g_configDir + "/" + name, ec);
            if (!ec && time > newest) newest = time;
        }
    }
    return newest;
}

} // namespace

void Input_Init(const std::string& configDir) {
    g_configDir = configDir;

    // Load custom/community gamepad mappings
    std::string userDb = g_configDir + "/gamecontrollerdb.txt";
    const char* basePath = SDL_GetBasePath();
    std::string exeDb = basePath ? (std::string(basePath) + "gamecontrollerdb.txt") : "";
    // Unreadable counts as missing; the throwing fs::exists would end the program
    auto exists = [](const std::string& path) {
        std::error_code ec;
        return fs::exists(path, ec);
    };
    if (exists(userDb)) {
        SDL_AddGamepadMappingsFromFile(userDb.c_str());
    } else if (!exeDb.empty() && exists(exeDb)) {
        SDL_AddGamepadMappingsFromFile(exeDb.c_str());
    } else if (exists("gamecontrollerdb.txt")) {
        SDL_AddGamepadMappingsFromFile("gamecontrollerdb.txt");
    } else if (exists("../gamecontrollerdb.txt")) {
        SDL_AddGamepadMappingsFromFile("../gamecontrollerdb.txt");
    }

    Input_LoadControls();
    Input_EnumerateConnectedGamepads();
}

void Input_Shutdown() {
    if (g_gamepad1) {
        SDL_CloseGamepad(g_gamepad1);
        g_gamepad1 = nullptr;
    }
    if (g_gamepad2) {
        SDL_CloseGamepad(g_gamepad2);
        g_gamepad2 = nullptr;
    }
}

void Input_EnumerateConnectedGamepads() {
    int numJoysticks = 0;
    SDL_JoystickID* joysticks = SDL_GetGamepads(&numJoysticks);
    if (joysticks) {
        for (int i = 0; i < numJoysticks; ++i) {
            if (!g_gamepad1) {
                g_gamepad1 = SDL_OpenGamepad(joysticks[i]);
            } else if (!g_gamepad2) {
                g_gamepad2 = SDL_OpenGamepad(joysticks[i]);
            }
        }
        SDL_free(joysticks);
    }
}

void Input_HandleDeviceEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
        // SDL also reports pads that were already open from the startup enumeration;
        // opening one again would make a single pad drive both players.
        if (SDL_GetGamepadFromID(event.gdevice.which)) return;
        if (!g_gamepad1) g_gamepad1 = SDL_OpenGamepad(event.gdevice.which);
        else if (!g_gamepad2) g_gamepad2 = SDL_OpenGamepad(event.gdevice.which);
    } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
        if (g_gamepad1 && SDL_GetGamepadID(g_gamepad1) == event.gdevice.which) {
            SDL_CloseGamepad(g_gamepad1);
            g_gamepad1 = nullptr;
        } else if (g_gamepad2 && SDL_GetGamepadID(g_gamepad2) == event.gdevice.which) {
            SDL_CloseGamepad(g_gamepad2);
            g_gamepad2 = nullptr;
        }
    }
}

void Input_LoadControls() {
    for (const Tab& tab : g_tabs) {
        for (int i = 0; i < tab.count; ++i) {
            tab.rows[i].key = tab.rows[i].defKey;
            tab.rows[i].button = tab.rows[i].defButton;
        }
    }
    // Saved choices go through Assign*, so they take keys away from untouched defaults
    for (int t = 0; t < TAB_COUNT; ++t) {
        const Tab& tab = g_tabs[t];
        ReadIni(g_configDir + "/" + tab.keyFile, tab, [](Binding& b, const std::string& value) {
            if (value == "none") {
                b.key = SDL_SCANCODE_UNKNOWN;
                return;
            }
            SDL_Scancode sc = SDL_GetScancodeFromName(value.c_str());
            if (sc == SDL_SCANCODE_UNKNOWN && value.length() == 1) {
                sc = SDL_GetScancodeFromKey(static_cast<SDL_Keycode>(value[0]), NULL);
            }
            if (sc != SDL_SCANCODE_UNKNOWN) AssignKey(b, sc);
        });
        ReadIni(g_configDir + "/" + tab.padFile, tab, [t](Binding& b, const std::string& value) {
            if (value == "none") {
                b.button = SDL_GAMEPAD_BUTTON_INVALID;
                return;
            }
            SDL_GamepadButton button = SDL_GetGamepadButtonFromString(value.c_str());
            if (button != SDL_GAMEPAD_BUTTON_INVALID) AssignButton(t, b, button);
        });
    }
}

void Input_CheckAutoReload() {
    static fs::file_time_type last = NewestControlsFile();
    fs::file_time_type current = NewestControlsFile();
    if (current != last) {
        last = current;
        Input_LoadControls();
    }
}

void Input_OpenConfig() {
    g_screen.open = true;
    g_screen.row = -1;
}

bool Input_IsConfigActive() {
    return g_screen.open;
}

bool Input_HandleConfigEvent(const SDL_Event& event) {
    if (!g_screen.open) return false;
    if (event.type == SDL_EVENT_GAMEPAD_ADDED || event.type == SDL_EVENT_GAMEPAD_REMOVED) return false;

    const Tab& tab = g_tabs[g_screen.tab];
    if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.key == SDLK_ESCAPE) {
            if (g_screen.row < 0) g_screen.open = false;
            g_screen.row = -1;
        } else if (g_screen.row >= 0 && !g_screen.pad && !event.key.repeat) {
            AssignKey(tab.rows[g_screen.row], event.key.scancode);
            SaveControls();
            g_screen.row = -1;
        }
    } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        if (g_screen.row >= 0 && g_screen.pad) {
            AssignButton(g_screen.tab, tab.rows[g_screen.row], static_cast<SDL_GamepadButton>(event.gbutton.button));
            SaveControls();
            g_screen.row = -1;
        }
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        SDL_Event click = event;
        SDL_Renderer* renderer = SDL_GetRenderer(SDL_GetWindowFromID(event.button.windowID));
        SDL_ConvertEventToRenderCoordinates(renderer, &click);
        HandleClick(click.button.x, click.button.y, click.button.button == SDL_BUTTON_RIGHT);
    }
    return true;
}

void Input_RenderConfigModal(SDL_Renderer* renderer) {
    if (!g_screen.open) return;

    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
    SDL_RenderFillRect(renderer, &PANEL);
    SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
    SDL_RenderRect(renderer, &PANEL);

    for (int t = 0; t < TAB_COUNT; ++t) {
        Box(renderer, TabRect(t), g_tabs[t].title, t == g_screen.tab);
    }

    const SDL_Color dim = { 150, 150, 150, 255 };
    Text(renderer, BoxRect(0, false).x + 11, 35, "Keyboard", dim);
    Text(renderer, BoxRect(0, true).x + 15, 35, "Gamepad", dim);

    const Tab& tab = g_tabs[g_screen.tab];
    for (int i = 0; i < tab.count; ++i) {
        const Binding& b = tab.rows[i];
        Text(renderer, 12, BoxRect(i, false).y + 2, b.label, { 220, 220, 220, 255 });
        for (bool pad : { false, true }) {
            bool waiting = i == g_screen.row && pad == g_screen.pad;
            Box(renderer, BoxRect(i, pad), waiting ? "Press..." : pad ? ButtonLabel(b) : KeyLabel(b), waiting);
        }
    }

    Text(renderer, 12, 170, g_screen.row < 0 ? "Click a box to change it" : "Esc cancels", dim);
    Text(renderer, 12, 180, "Right-click a box to clear it", dim);
    Box(renderer, DEFAULTS_BUTTON, "Defaults", false);
    Box(renderer, DONE_BUTTON, "Done", false);
}

Hotkey Input_HotkeyFromEvent(const SDL_Event& event) {
    for (int i = 0; i < HK_COUNT; ++i) {
        const Binding& b = g_hotkeys[i];
        if (event.type == SDL_EVENT_KEY_DOWN && b.key != SDL_SCANCODE_UNKNOWN && event.key.scancode == b.key) {
            return static_cast<Hotkey>(i);
        }
        if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && g_gamepad1 &&
            event.gbutton.which == SDL_GetGamepadID(g_gamepad1) && event.gbutton.button == b.button) {
            return static_cast<Hotkey>(i);
        }
    }
    return HK_COUNT;
}

const char* Input_HotkeyName(Hotkey key) {
    return SDL_GetScancodeName(g_hotkeys[key].key);
}

void Input_Poll(unsigned char input[17], bool leftDiffA, bool rightDiffA) {
    const bool* keys = SDL_GetKeyboardState(NULL);
    std::memset(input, 0, 17);

    auto held = [&](const Binding& b, SDL_Gamepad* pad) {
        return keys[b.key] || (pad && SDL_GetGamepadButton(pad, b.button));
    };

    auto pollPlayer = [&](const Binding* rows, SDL_Gamepad* pad, unsigned char* out) {
        int16_t axisX = pad ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) : 0;
        int16_t axisY = pad ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) : 0;
        out[0] = held(rows[ACT_RIGHT], pad) || axisX > JOYSTICK_DEADZONE;
        out[1] = held(rows[ACT_LEFT], pad) || axisX < -JOYSTICK_DEADZONE;
        out[2] = held(rows[ACT_DOWN], pad) || axisY > JOYSTICK_DEADZONE;
        out[3] = held(rows[ACT_UP], pad) || axisY < -JOYSTICK_DEADZONE;
        out[4] = held(rows[ACT_FIRE1], pad);
        out[5] = held(rows[ACT_FIRE2], pad);
    };

    pollPlayer(g_p1, g_gamepad1, &input[0x00]);
    pollPlayer(g_p2, g_gamepad2, &input[0x06]);

    // Console Switches & RIOT Offsets (0x0C: Reset, 0x0D: Select, 0x0E: Pause, 0x0F: Left Diff, 0x10: Right Diff)
    input[0x0c] = held(g_hotkeys[HK_CONSOLE_RESET], g_gamepad1);
    input[0x0d] = held(g_hotkeys[HK_CONSOLE_SELECT], g_gamepad1);
    input[0x0f] = leftDiffA;
    input[0x10] = rightDiffA;
}
