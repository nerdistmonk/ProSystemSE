#include <SDL3/SDL.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <mutex>
#include <utility>

#include "ProSystem.h"
#include "Cartridge.h"
#include "Database.h"
#include "Bios.h"
#include "Audio.h"
#include "Menu.h"
#include "Input.h"
#include "Video.h"

namespace fs = std::filesystem;

constexpr size_t MAX_RECENT_ROMS = 5;

// The ROM waiting to be loaded. The file dialog may call back on another thread.
class PendingRom {
public:
    void Set(const std::string& path) {
        const std::lock_guard<std::mutex> guard(m_lock);
        m_path = path;
    }

    // Returns an empty string when nothing is waiting
    std::string Take() {
        const std::lock_guard<std::mutex> guard(m_lock);
        return std::exchange(m_path, {});
    }

private:
    std::mutex m_lock;
    std::string m_path;
};

static PendingRom g_pendingRom;

static void SDLCALL OpenRomCallback(void*, const char* const* filelist, int) {
    if (filelist && *filelist) {
        g_pendingRom.Set(*filelist);
    }
}

static std::vector<std::string> g_recentRoms;
static std::string g_configDir;
static std::string g_lastRomDir = "";

// Unreadable counts as missing; the throwing fs::exists would end the program
static bool FileExists(const fs::path& path) {
    std::error_code ec;
    return fs::exists(path, ec);
}

void LoadConfigHistory() {
    const char* home = std::getenv("HOME");
    if (!home) return;
    g_configDir = std::string(home) + "/.config/prosystem";
    // If this fails, nothing gets saved but the emulator still runs
    std::error_code dirError;
    fs::create_directories(g_configDir, dirError);

    std::ifstream infile(g_configDir + "/history.txt");
    std::string line;
    g_recentRoms.clear();
    while (std::getline(infile, line)) {
        if (!line.empty() && FileExists(line)) {
            g_recentRoms.push_back(line);
            if (g_recentRoms.size() >= MAX_RECENT_ROMS) break;
        }
    }

    std::ifstream dirFile(g_configDir + "/lastdir.txt");
    if (std::getline(dirFile, line) && FileExists(line)) {
        g_lastRomDir = line;
    }
}

void SaveConfigHistory(const std::string& romPath) {
    if (romPath.empty()) return;

    // Stored in full so the entry still works when launched from another folder
    std::error_code ec;
    const fs::path p = fs::absolute(romPath, ec);
    const std::string newPath = ec ? romPath : p.string();

    if (FileExists(p)) {
        g_lastRomDir = p.parent_path().string();
        std::ofstream dirFile(g_configDir + "/lastdir.txt");
        dirFile << g_lastRomDir << "\n";
    }

    auto it = std::find(g_recentRoms.begin(), g_recentRoms.end(), newPath);
    if (it != g_recentRoms.end()) {
        g_recentRoms.erase(it);
    }
    g_recentRoms.insert(g_recentRoms.begin(), newPath);
    if (g_recentRoms.size() > MAX_RECENT_ROMS) {
        g_recentRoms.pop_back();
    }

    std::ofstream outfile(g_configDir + "/history.txt");
    for (const auto& path : g_recentRoms) {
        outfile << path << "\n";
    }
}

// The user's saved choices; command-line flags apply to one run and aren't stored
struct Settings {
    bool xbrz = false;
    bool aspect = true;
    bool fullscreen = false;
    byte region = REGION_AUTO;
    int sampleRate = 44100;
    int volume = 100;
    bool muted = false;
};

static Settings g_settings;

static bool IsSupportedRate(int rate) {
    return rate == 11025 || rate == 22050 || rate == 44100 || rate == 48000;
}

void LoadIniSettings() {
    std::ifstream ini(g_configDir + "/prosystem.ini");
    if (!ini.is_open()) return;

    std::string line;
    while (std::getline(ini, line)) {
        auto pos = line.find('=');
        if (pos == std::string::npos) continue;

        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);

        key.erase(0, key.find_first_not_of(" \t\r\n"));
        key.erase(key.find_last_not_of(" \t\r\n") + 1);
        val.erase(0, val.find_first_not_of(" \t\r\n"));
        val.erase(val.find_last_not_of(" \t\r\n") + 1);

        const bool on = (val == "1" || val == "true" || val == "on");
        if (key == "xbrz") {
            g_settings.xbrz = on;
        } else if (key == "aspect") {
            g_settings.aspect = on;
        } else if (key == "fullscreen") {
            g_settings.fullscreen = on;
        } else if (key == "region") {
            g_settings.region = (val == "ntsc") ? REGION_NTSC : (val == "pal") ? REGION_PAL : REGION_AUTO;
        } else if (key == "samplerate") {
            int rate = std::atoi(val.c_str());
            if (IsSupportedRate(rate)) g_settings.sampleRate = rate;
        } else if (key == "volume") {
            g_settings.volume = std::clamp(std::atoi(val.c_str()), 0, 100);
        } else if (key == "mute") {
            g_settings.muted = on;
        }
    }
}

void SaveIniSettings() {
    std::ofstream ini(g_configDir + "/prosystem.ini");
    if (!ini.is_open()) return;

    ini << "[Video]\n"
        << "xbrz=" << g_settings.xbrz << "\n"
        << "aspect=" << g_settings.aspect << "\n"
        << "fullscreen=" << g_settings.fullscreen << "\n"
        << "[Emulation]\n"
        << "region=" << (g_settings.region == REGION_NTSC ? "ntsc" : g_settings.region == REGION_PAL ? "pal" : "auto") << "\n"
        << "[Audio]\n"
        << "samplerate=" << g_settings.sampleRate << "\n"
        << "volume=" << g_settings.volume << "\n"
        << "mute=" << g_settings.muted << "\n";
}

void LoadBios(const std::string& configDir) {
    std::vector<std::string> searchPaths;

    // Location 1: ~/.config/prosystem/
    searchPaths.push_back(configDir + "/7800.rom");
    searchPaths.push_back(configDir + "/bios.rom");

    // Location 2: Executable folder
    const char* basePath = SDL_GetBasePath();
    if (basePath) {
        searchPaths.push_back(std::string(basePath) + "7800.rom");
        searchPaths.push_back(std::string(basePath) + "bios.rom");
    }

    // Working directory fallbacks
    searchPaths.push_back("7800.rom");
    searchPaths.push_back("bios.rom");
    searchPaths.push_back("../7800.rom");
    searchPaths.push_back("../bios.rom");

    for (const auto& path : searchPaths) {
        if (FileExists(path)) {
            if (bios_Load(path)) {
                bios_enabled = true;
                std::cout << "Loaded 7800 BIOS: " << path << std::endl;
                return;
            }
        }
    }

    bios_enabled = false;
    std::cout << "No BIOS found (checked config dir and executable dir). Using fast HLE boot." << std::endl;
}

bool LoadRomAndApplyDatabase(const std::string& path) {
    static std::string dbPath;
    const char* basePath = SDL_GetBasePath();

    std::string configDb = g_configDir + "/ProSystem.dat";
    std::string exeDb = basePath ? (std::string(basePath) + "ProSystem.dat") : "";

    if (FileExists(configDb)) {
        dbPath = configDb;
        database_filename = dbPath.c_str();
    } else if (!exeDb.empty() && FileExists(exeDb)) {
        dbPath = exeDb;
        database_filename = dbPath.c_str();
    } else if (FileExists("ProSystem.dat")) {
        database_filename = "ProSystem.dat";
    } else if (FileExists("../ProSystem.dat")) {
        database_filename = "../ProSystem.dat";
    }

    if (cartridge_Load(path)) {
        database_Load(cartridge_digest);
        prosystem_Reset();
        return true;
    }
    return false;
}

int main(int argc, char* argv[]) {
    bool startFullscreen = false;
    int targetSampleRate = 0; // 0 = not given on the command line
    bool cliXbrzSet = false;
    bool cliXbrzVal = false;
    std::string romPathFromArgs = "";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-f" || arg == "--fullscreen") {
            startFullscreen = true;
        } else if (arg == "-x" || arg == "--xbrz") {
            cliXbrzSet = true;
            cliXbrzVal = true;
        } else if (arg == "--no-xbrz") {
            cliXbrzSet = true;
            cliXbrzVal = false;
        } else if ((arg == "-s" || arg == "--samplerate") && i + 1 < argc) {
            const char* value = argv[++i];
            int rate = std::atoi(value);
            if (IsSupportedRate(rate)) {
                targetSampleRate = rate;
            } else {
                std::cerr << "Warning: Unsupported sample rate '" << value << "'. Use 11025, 22050, 44100 or 48000.\n";
            }
        } else if ((arg == "-r" || arg == "--region") && i + 1 < argc) {
            std::string reg = argv[++i];
            for (auto& c : reg) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (reg == "ntsc" || reg == "60") {
                region_type = REGION_NTSC;
            } else if (reg == "pal" || reg == "50") {
                region_type = REGION_PAL;
            } else {
                std::cerr << "Warning: Unknown region '" << reg << "'. Use 'ntsc' or 'pal'.\n";
            }
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: prosystem [options] [rom_path]\n\n"
                      << "Options:\n"
                      << "  -f, --fullscreen          Start in borderless fullscreen\n"
                      << "  -x, --xbrz                Enable 2x xBRZ scaling filter\n"
                      << "      --no-xbrz             Disable 2x xBRZ scaling filter\n"
                      << "  -s, --samplerate <rate>   Set audio sample rate (11025, 22050, 44100, 48000)\n"
                      << "  -r, --region <ntsc|pal>   Force NTSC (60Hz) or PAL (50Hz)\n"
                      << "  -h, --help                Show this help message\n";
            return 0;
        } else if (arg[0] != '-') {
            romPathFromArgs = arg;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
        }
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (!Video_Init("ProSystem SE - Atari 7800", 640, 446)) {
        SDL_Quit();
        return 1;
    }

    database_Initialize();
    LoadConfigHistory();

    // Saved settings, with the command line taking priority
    LoadIniSettings();
    if (startFullscreen || g_settings.fullscreen) {
        Video_ToggleFullscreen();
    }
    if (!g_settings.aspect) {
        Video_ToggleAspectRatio();
    }
    if (cliXbrzSet ? cliXbrzVal : g_settings.xbrz) {
        Video_SetFilter(true);
    }
    if (region_type == REGION_AUTO) {
        region_type = g_settings.region;
    }
    if (targetSampleRate == 0) {
        targetSampleRate = g_settings.sampleRate;
    }

    LoadBios(g_configDir);

    Audio_Init(targetSampleRate);
    Audio_SetVolume(static_cast<float>(g_settings.volume) / 100.0f);
    Audio_SetMuted(g_settings.muted);
    Menu_Init();
    Menu_UpdateAudioFreqLabel(targetSampleRate);
    Menu_UpdateVolumeLabels(g_settings.muted, g_settings.volume);
    Menu_UpdateFilterLabel(Video_IsFilterEnabled());
    Menu_UpdateAspectLabel(Video_IsAspectPreserved());

    auto UpdateRecentMenu = []() {
        std::vector<std::string> names;
        for (const auto& path : g_recentRoms) names.push_back(fs::path(path).stem().string());
        Menu_UpdateRecent(names);
    };
    UpdateRecentMenu();

    auto ToggleFullscreen = []() {
        Video_ToggleFullscreen();
        g_settings.fullscreen = Video_IsFullscreen();
        SaveIniSettings();
    };

    auto SetSampleRate = [](int rate) {
        Audio_SetTargetFrequency(rate);
        Menu_UpdateAudioFreqLabel(rate);
        g_settings.sampleRate = rate;
        SaveIniSettings();
    };

    auto SetVolume = [](bool muted, int volume) {
        Audio_SetMuted(muted);
        Audio_SetVolume(static_cast<float>(volume) / 100.0f);
        Menu_UpdateVolumeLabels(muted, volume);
        g_settings.muted = muted;
        g_settings.volume = volume;
        SaveIniSettings();
    };

    auto UpdateRegionMenu = []() {
        Menu_UpdateRegionLabel(region_type == REGION_NTSC ? 1 : region_type == REGION_PAL ? 2 : 0);
    };

    // Games set themselves up at boot, so a region change restarts the running one
    auto SetRegion = [&](byte type) {
        bool wasPal = region_IsPal();
        region_type = type;
        g_settings.region = type;
        SaveIniSettings();
        UpdateRegionMenu();
        if (prosystem_active && region_IsPal() != wasPal) {
            bios_bypass = false; // the BIOS may accept the game in the other region
            prosystem_Reset();
            Audio_Clear();
        }
    };

    UpdateRegionMenu();

    Input_Init(g_configDir);

    // A short message shown for a few seconds at the bottom of the picture
    std::string messageTitle, messageDetail;
    uint64_t messageUntil = 0;
    auto ShowMessage = [&](const std::string& title, const std::string& detail) {
        messageTitle = title;
        messageDetail = detail;
        messageUntil = SDL_GetTicks() + 4000;
    };
    auto ReportLoadFailure = [&](const std::string& path) {
        ShowMessage("Couldn't load this file:", fs::path(path).filename().string());
        std::cerr << "Could not load: " << path << std::endl;
    };

    std::string currentRomPath = "";
    if (!romPathFromArgs.empty()) {
        currentRomPath = romPathFromArgs;
        if (LoadRomAndApplyDatabase(currentRomPath)) {
            Audio_Clear();
            SaveConfigHistory(currentRomPath);
            UpdateRecentMenu();
        } else {
            ReportLoadFailure(currentRomPath);
        }
    }

    auto TriggerOpenFileDialog = [&]() {
        static const SDL_DialogFileFilter filters[] = {
            { "Atari 7800 ROMs (*.a78, *.bin, *.zip)", "a78;bin;zip" },
            { "All Files", "*" }
        };
        const char* defaultLoc = g_lastRomDir.empty() ? NULL : g_lastRomDir.c_str();
        SDL_ShowOpenFileDialog(OpenRomCallback, NULL, Video_GetWindow(), filters, 2, defaultLoc, false);
    };

    bool running = true;
    bool leftDiffA = false;
    bool rightDiffA = false;
    bool pausedByFocusLoss = false;
    int saveSlot = 1;

    // Each game gets its own slots, named after its ROM file
    auto SlotPath = [&]() {
        std::string legacy = "slot_" + std::to_string(saveSlot) + ".sav";
        if (g_configDir.empty()) return legacy;
        std::string name = fs::path(cartridge_filename).stem().string();
        return g_configDir + "/saves/" + name + ".slot" + std::to_string(saveSlot) + ".sav";
    };

    auto QuickSave = [&]() {
        // The BIOS is still running, and a state taken now doesn't restore properly
        if (bios_waiting) {
            ShowMessage("Can't save yet:", "wait for the game to start");
            return;
        }
        std::error_code ec;
        if (!g_configDir.empty()) fs::create_directories(g_configDir + "/saves", ec);
        prosystem_Save(SlotPath(), true);
    };

    auto QuickLoad = [&]() {
        std::error_code ec;
        std::string path = SlotPath();
        // Fall back to a save from older versions, which the core rejects if it's another game's
        if (!fs::exists(path, ec)) path = "slot_" + std::to_string(saveSlot) + ".sav";
        prosystem_Load(path);
        Audio_Clear();
    };

    SDL_Event event;
    byte input[17] = {0};
    uint64_t nextFrameTime = SDL_GetTicksNS();

    while (running) {
        float mouseX = -1.0f, mouseY = -1.0f;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }

            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                if (prosystem_active && !prosystem_paused) {
                    prosystem_Pause(true);
                    Audio_Clear();
                    pausedByFocusLoss = true;
                }
            } else if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
                if (pausedByFocusLoss) {
                    pausedByFocusLoss = false;
                    if (prosystem_active) {
                        prosystem_Pause(false);
                        nextFrameTime = SDL_GetTicksNS();
                    }
                }
            }

            // Intercept modal configuration (keyboard or gamepad) if active
            if (Input_HandleConfigEvent(event)) {
                continue;
            }

            if (event.type == SDL_EVENT_GAMEPAD_ADDED || event.type == SDL_EVENT_GAMEPAD_REMOVED) {
                Input_HandleDeviceEvent(event);
            } else if (event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                SDL_ConvertEventToRenderCoordinates(Video_GetRenderer(), &event);
                if (event.type == SDL_EVENT_MOUSE_MOTION) {
                    mouseX = event.motion.x;
                    mouseY = event.motion.y;
                } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    mouseX = event.button.x;
                    mouseY = event.button.y;
                }

                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
                    MenuCommand cmd = Menu_HandleClick(mouseX, mouseY, Video_IsFullscreen(), VISIBLE_WIDTH);

                    if (cmd == CMD_FILE_OPEN) {
                        TriggerOpenFileDialog();
                    } else if (cmd == CMD_FILE_CLOSE) {
                        prosystem_Close();
                        Audio_Clear();
                    } else if (cmd == CMD_FILE_SAVE && prosystem_active) {
                        QuickSave();
                    } else if (cmd == CMD_FILE_LOAD && prosystem_active) {
                        QuickLoad();
                    } else if (cmd == CMD_FILE_SLOT) {
                        saveSlot = (saveSlot % 9) + 1;
                        Menu_UpdateSaveSlotLabel(saveSlot);
                    } else if (cmd >= CMD_FILE_RECENT && cmd < CMD_FILE_RECENT + static_cast<int>(g_recentRoms.size())) {
                        g_pendingRom.Set(g_recentRoms[static_cast<size_t>(cmd - CMD_FILE_RECENT)]);
                    } else if (cmd == CMD_FILE_EXIT) {
                        running = false;
                    } else if (cmd == CMD_EMU_RESET && prosystem_active) {
                        prosystem_Reset();
                        Audio_Clear();
                    } else if (cmd == CMD_EMU_PAUSE && prosystem_active) {
                        prosystem_Pause(!prosystem_paused);
                        Audio_Clear();
                    } else if (cmd == CMD_EMU_REGION_AUTO) {
                        SetRegion(REGION_AUTO);
                    } else if (cmd == CMD_EMU_REGION_NTSC) {
                        SetRegion(REGION_NTSC);
                    } else if (cmd == CMD_EMU_REGION_PAL) {
                        SetRegion(REGION_PAL);
                    } else if (cmd == CMD_EMU_DIFF_LEFT) {
                        leftDiffA = !leftDiffA;
                        Menu_UpdateDiffLeftLabel(leftDiffA);
                    } else if (cmd == CMD_EMU_DIFF_RIGHT) {
                        rightDiffA = !rightDiffA;
                        Menu_UpdateDiffRightLabel(rightDiffA);
                    } else if (cmd == CMD_CONTROLS_CONFIG) {
                        Input_OpenConfig();
                    } else if (cmd == CMD_VIDEO_ASPECT_TOGGLE) {
                        Video_ToggleAspectRatio();
                        Menu_UpdateAspectLabel(Video_IsAspectPreserved());
                        g_settings.aspect = Video_IsAspectPreserved();
                        SaveIniSettings();
                    } else if (cmd == CMD_VIDEO_FULLSCREEN) {
                        ToggleFullscreen();
                    } else if (cmd == CMD_VIDEO_SCREENSHOT) {
                        Video_SaveScreenshot();
                    } else if (cmd == CMD_VIDEO_FILTER_XBRZ) {
                        Video_ToggleFilter();
                        Menu_UpdateFilterLabel(Video_IsFilterEnabled());
                        g_settings.xbrz = Video_IsFilterEnabled();
                        SaveIniSettings();
                    } else if (cmd == CMD_AUDIO_MUTE) {
                        SetVolume(!g_settings.muted, g_settings.volume);
                    } else if (cmd == CMD_AUDIO_FREQ_11025) {
                        SetSampleRate(11025);
                    } else if (cmd == CMD_AUDIO_FREQ_22050) {
                        SetSampleRate(22050);
                    } else if (cmd == CMD_AUDIO_FREQ_44100) {
                        SetSampleRate(44100);
                    } else if (cmd == CMD_AUDIO_FREQ_48000) {
                        SetSampleRate(48000);
                    } else if (cmd == CMD_AUDIO_VOL_100) {
                        SetVolume(g_settings.muted, 100);
                    } else if (cmd == CMD_AUDIO_VOL_50) {
                        SetVolume(g_settings.muted, 50);
                    }
                }
            } else if (event.type == SDL_EVENT_KEY_DOWN && (event.key.mod & SDL_KMOD_ALT) && event.key.key == SDLK_RETURN) {
                ToggleFullscreen();
                Menu_SetActiveCategory(-1);
            } else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                Hotkey hotkey = Input_HotkeyFromEvent(event);
                // F2 stays as a second way to open a ROM, unless it was assigned to something else
                if (hotkey == HK_COUNT && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F2) {
                    hotkey = HK_OPEN;
                }

                if (hotkey == HK_FULLSCREEN) {
                    ToggleFullscreen();
                    Menu_SetActiveCategory(-1);
                } else if (hotkey == HK_SCREENSHOT) {
                    Video_SaveScreenshot();
                } else if (hotkey == HK_OPEN) {
                    TriggerOpenFileDialog();
                } else if (hotkey == HK_RESET_GAME && prosystem_active) {
                    prosystem_Reset();
                    Audio_Clear();
                } else if (hotkey == HK_SAVE && prosystem_active) {
                    QuickSave();
                } else if (hotkey == HK_LOAD && prosystem_active) {
                    QuickLoad();
                } else if (hotkey == HK_SLOT) {
                    saveSlot = (saveSlot % 9) + 1;
                    Menu_UpdateSaveSlotLabel(saveSlot);
                } else if (hotkey == HK_PAUSE && prosystem_active) {
                    prosystem_Pause(!prosystem_paused);
                    Audio_Clear();
                }
            }
        }

        const std::string chosenRom = g_pendingRom.Take();
        if (!chosenRom.empty()) {
            if (LoadRomAndApplyDatabase(chosenRom)) {
                Audio_Clear();
                currentRomPath = chosenRom;
                SaveConfigHistory(currentRomPath);
                UpdateRecentMenu();
                messageUntil = 0;
            } else {
                ReportLoadFailure(chosenRom);
            }
        }

        Video_ClearScreen();

        if (prosystem_active && !prosystem_paused && !Input_IsConfigActive()) {
            Input_CheckAutoReload();

            int targetFreq = (prosystem_frequency > 0) ? prosystem_frequency : 60;

            Input_Poll(input, leftDiffA, rightDiffA);
            prosystem_ExecuteFrame(input);
            Audio_ProcessFrame();
            Video_RenderFrame();

            uint64_t framePeriodNs = 1000000000ULL / targetFreq;
            uint64_t now = SDL_GetTicksNS();
            if (now < nextFrameTime) {
                SDL_DelayNS(nextFrameTime - now);
            } else if (now - nextFrameTime > 3 * framePeriodNs) {
                // After a pause or stall, start over instead of racing to catch up
                nextFrameTime = now;
            }
            // Advance from the deadline, not the wake-up time, so lateness doesn't add up
            nextFrameTime += framePeriodNs;
        } else if (!prosystem_active) {
            Video_RenderText(50.0f, 110.0f, "Press O or F2 to Load a ROM");
            SDL_Delay(16);
        } else if (Input_IsConfigActive() || prosystem_paused) {
            Video_RenderFrame();
            SDL_Delay(16);
        }

        if (SDL_GetTicks() < messageUntil) {
            const float top = static_cast<float>(maria_visibleArea.GetHeight()) - 30.0f;
            SDL_FRect box = { 4, top, VISIBLE_WIDTH - 8, 26 };
            SDL_SetRenderDrawColor(Video_GetRenderer(), 60, 20, 20, 255);
            SDL_RenderFillRect(Video_GetRenderer(), &box);
            Video_RenderText(8, top + 4, messageTitle.c_str());
            // The debug font fits 38 characters in the box
            Video_RenderText(8, top + 15, messageDetail.substr(0, 38).c_str());
        }

        // Render Menu Bar (Windowed)
        Menu_Render(Video_GetRenderer(), Video_IsFullscreen(), VISIBLE_WIDTH);

        // Input Configuration In-Engine Modal Overlay (Keyboard or Gamepad)
        Input_RenderConfigModal(Video_GetRenderer());

        Video_Present();
    }

    prosystem_Close();
    Input_Shutdown();
    Audio_Shutdown();
    Video_Shutdown();
    SDL_Quit();

    return 0;
}
