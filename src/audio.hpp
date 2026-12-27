#pragma once
#include "game.hpp"
#include <SDL.h>
namespace hg {
class Audio {
    SDL_AudioDeviceID dev = 0;
    struct Track {
        vector<Sint16> data;
        double pos = 0, speed = 1;
        float gain = 0;
        float sample(bool loop) {
            if (data.empty())
                return 0;
            if (pos >= data.size()) {
                if (!loop)
                    return 0;
                pos = 0;
            }
            float value = data[size_t(pos)] * gain;
            pos += speed;
            return value;
        }
    } music, water, tap;
    static void mix(void *ctx, Uint8 *stream, int len) {
        auto &a = *static_cast<Audio *>(ctx);
        auto *out = reinterpret_cast<Sint16 *>(stream);
        for (int i = 0; i < len / 2; ++i)
            out[i] = Sint16(std::clamp(a.music.sample(true) + a.water.sample(true) + a.tap.sample(false),
                                       -32767.f, 32767.f));
    }

  public:
    void init(const fs::path &dir) {
        SDL_AudioSpec spec{};
        spec.freq = 32000;
        spec.format = AUDIO_S16LSB;
        spec.channels = 1;
        spec.samples = 512;
        spec.callback = mix;
        spec.userdata = this;
        auto load = [&](Track &track, const char *name) {
            Uint8 *bytes = nullptr;
            Uint32 len = 0;
            SDL_AudioSpec wav{};
            if (!SDL_LoadWAV((dir / name).c_str(), &wav, &bytes, &len))
                return;
            if (wav.freq == spec.freq && wav.channels == 1 && wav.format == spec.format)
                track.data.assign((Sint16 *)bytes, (Sint16 *)(bytes + len));
            SDL_FreeWAV(bytes);
        };
        load(music, "piano.wav");
        load(water, "garden.wav");
        load(tap, "tap.wav");
        tap.pos = tap.data.size();
        dev = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (dev)
            SDL_PauseAudioDevice(dev, 0);
    }
    bool ready() const { return dev && !music.data.empty() && !water.data.empty() && !tap.data.empty(); }
    void volume(const Profile &p) {
        if (!dev)
            return;
        SDL_LockAudioDevice(dev);
        music.gain = p.opt[Music] * .077f;
        water.gain = p.opt[Ambient] * .75f;
        tap.gain = p.opt[Effects] * .052f;
        SDL_UnlockAudioDevice(dev);
    }
    void play(double pitch = 1) {
        if (!dev)
            return;
        SDL_LockAudioDevice(dev);
        tap.speed = pitch;
        tap.pos = 0;
        SDL_UnlockAudioDevice(dev);
    }
    ~Audio() {
        if (dev)
            SDL_CloseAudioDevice(dev);
    }
};
} // namespace hg
