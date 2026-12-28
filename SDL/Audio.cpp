#include "Audio.h"
#include "Tia.h"
#include "Pokey.h"
#include "Cartridge.h"
#include "ProSystem.h"

#include <SDL3/SDL.h>
#include <algorithm>

// The queue is held near this many frames; playback speed is nudged by up to 0.5% to do it
static constexpr int TARGET_QUEUED_FRAMES = 3;
static constexpr float MAX_SPEED_CORRECTION = 0.005f;

static SDL_AudioStream* g_audioStream = nullptr;
static int g_sourceFreq = 524 * 60;
static int g_targetFreq = 44100;
static float g_volume = 1.0f;
static bool g_isMuted = false;

static bool RecreateAudioStream() {
    if (g_audioStream) {
        SDL_DestroyAudioStream(g_audioStream);
        g_audioStream = nullptr;
    }

    SDL_AudioSpec srcSpec;
    SDL_zero(srcSpec);
    srcSpec.format = SDL_AUDIO_U8;
    srcSpec.channels = 1;
    srcSpec.freq = g_sourceFreq;

    SDL_AudioSpec dstSpec;
    SDL_zero(dstSpec);
    dstSpec.format = SDL_AUDIO_U8;
    dstSpec.channels = 1;
    dstSpec.freq = g_targetFreq;

    g_audioStream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &dstSpec,
        NULL,
        NULL
    );

    if (g_audioStream) {
        SDL_SetAudioStreamFormat(g_audioStream, &srcSpec, &dstSpec);
        SDL_ResumeAudioStreamDevice(g_audioStream);
        return true;
    }
    return false;
}

bool Audio_Init(int targetFreq) {
    g_targetFreq = targetFreq;
    return RecreateAudioStream();
}

void Audio_Shutdown() {
    if (g_audioStream) {
        SDL_DestroyAudioStream(g_audioStream);
        g_audioStream = nullptr;
    }
}

void Audio_Clear() {
    tia_Clear();
    pokey_Clear();
    if (g_audioStream) {
        SDL_ClearAudioStream(g_audioStream);
    }
}

// Changes the input rate without reopening the device, which would drop the queue
static void SetSourceFrequency(int sourceFreq) {
    if (g_sourceFreq == sourceFreq) return;

    SDL_AudioSpec srcSpec;
    SDL_zero(srcSpec);
    srcSpec.format = SDL_AUDIO_U8;
    srcSpec.channels = 1;
    srcSpec.freq = sourceFreq;
    if (SDL_SetAudioStreamFormat(g_audioStream, &srcSpec, NULL)) {
        g_sourceFreq = sourceFreq;
    }
}

void Audio_ProcessFrame() {
    if (!g_audioStream || g_isMuted) return;

    // One frame is 524 samples for NTSC timing and 624 for PAL
    const int samples = std::min<int>(tia_size, TIA_BUFFER_SIZE);
    SetSourceFrequency(samples * prosystem_frequency);

    uint8_t frameAudio[TIA_BUFFER_SIZE];
    for (int i = 0; i < samples; ++i) {
        int16_t mixed = static_cast<int16_t>(tia_buffer[i]);
        if (cartridge_pokey || cartridge_pokey_base) {
            mixed = (mixed + static_cast<int16_t>(pokey_buffer[i])) / 2;
        }
        mixed = static_cast<int16_t>(g_volume * mixed);
        frameAudio[i] = static_cast<uint8_t>(std::clamp<int16_t>(mixed, 0, 255));
    }

    const int target = samples * TARGET_QUEUED_FRAMES;
    int queued = SDL_GetAudioStreamQueued(g_audioStream);

    if (queued == 0) {
        // Starting up or recovering from a stall: rebuild the cushion with silence
        static const uint8_t silence[TIA_BUFFER_SIZE] = {0};
        for (int i = 0; i < TARGET_QUEUED_FRAMES; ++i) {
            SDL_PutAudioStreamData(g_audioStream, silence, samples);
        }
        queued = target;
    } else if (queued < samples) {
        // Too far behind to correct by speed (e.g. a display slower than the game)
        SDL_PutAudioStreamData(g_audioStream, frameAudio, samples);
    } else if (queued > target * 3) {
        return;
    }

    const float error = std::clamp(static_cast<float>(queued - target) / static_cast<float>(target), -1.0f, 1.0f);
    SDL_SetAudioStreamFrequencyRatio(g_audioStream, 1.0f + error * MAX_SPEED_CORRECTION);
    SDL_PutAudioStreamData(g_audioStream, frameAudio, samples);
}

void Audio_SetVolume(float volume) {
    g_volume = std::clamp(volume, 0.0f, 1.0f);
}

float Audio_GetVolume() {
    return g_volume;
}

void Audio_SetMuted(bool muted) {
    g_isMuted = muted;
}

bool Audio_IsMuted() {
    return g_isMuted;
}

bool Audio_ToggleMute() {
    g_isMuted = !g_isMuted;
    return g_isMuted;
}

void Audio_SetTargetFrequency(int targetFreq) {
    if (g_targetFreq != targetFreq) {
        g_targetFreq = targetFreq;
        RecreateAudioStream();
    }
}

int Audio_GetTargetFrequency() {
    return g_targetFreq;
}
