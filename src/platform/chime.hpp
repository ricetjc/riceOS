#pragma once

#include <SDL2/SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numbers>

namespace riceos {

// Queue a short, fading tone. SDL plays it independently of the UI loop.
class Chime {
public:
    explicit Chime(std::chrono::seconds timeout, double amplitude = 0.11) : timeout_(timeout) {
        if (timeout.count() == 0) return;
        SDL_AudioSpec spec{};
        spec.freq = rate;
        spec.format = AUDIO_F32SYS;
        spec.channels = 1;
        spec.samples = 1024;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
            device_ = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (!device_) {
            std::cerr << "Chime unavailable: " << SDL_GetError() << '\n';
            return;
        }
        for (int i = 0; i < rate; ++i) {
            const double t = static_cast<double>(i) / rate;
            const double phase = 2 * std::numbers::pi * 523.25 * t;
            const double envelope = std::min(1.0, t * 50) * std::exp(-6 * t);
            tone_[i] = static_cast<float>(amplitude * envelope * (std::sin(phase) + 0.3 * std::sin(2 * phase)));
        }
        SDL_PauseAudioDevice(device_, 0);
    }

    ~Chime() { if (device_) SDL_CloseAudioDevice(device_); }
    Chime(const Chime&) = delete;
    Chime& operator=(const Chime&) = delete;

    void start(std::chrono::steady_clock::time_point now) {
        if (!device_) return;
        active_ = true;
        next_ = now;
        stop_ = now + timeout_;
    }

    void update(bool finished, std::chrono::steady_clock::time_point now) {
        if (!active_) return;
        if (!finished || now >= stop_) {
            SDL_ClearQueuedAudio(device_);
            active_ = false;
        } else if (now >= next_) {
            SDL_QueueAudio(device_, tone_.data(), tone_.size() * sizeof(float));
            next_ = now + std::chrono::milliseconds{1500};
        }
    }

private:
    static constexpr int rate = 24000;
    std::array<float, rate> tone_{};
    SDL_AudioDeviceID device_{};
    std::chrono::seconds timeout_;
    std::chrono::steady_clock::time_point next_, stop_;
    bool active_ = false;
};

} // namespace riceos
