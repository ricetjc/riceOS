#include "lvgl.h"
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#include "src/drivers/evdev/lv_evdev.h"
#include "../apps/timer_screen.hpp"
#include "boot_clock.hpp"
#include "chime.hpp"

#include <SDL2/SDL.h>
#include <csignal>
#include <iostream>
#include <thread>

namespace {
constexpr auto framebuffer = "/dev/fb0";
constexpr auto touchscreen = "/dev/input/by-path/pci-0000:00:1d.2-usb-0:2:1.0-event-mouse";

volatile std::sig_atomic_t running = 1;

void stop(int) {
    running = 0;
}
}

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Usage: riceos_joggler [touchscreen-device]\n";
        return 1;
    }
    const char* input_path = argc == 2 ? argv[1] : touchscreen;

    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    lv_init();

    auto* display = lv_linux_fbdev_create();
    if (display) lv_linux_fbdev_set_file(display, framebuffer);
    if (!display || !lv_display_get_buf_active(display)) {
        std::cerr << "Could not initialise " << framebuffer << '\n';
        lv_deinit();
        return 1;
    }

    auto* input = lv_evdev_create(LV_INDEV_TYPE_POINTER, input_path);
    if (!input) {
        std::cerr << "Could not open touchscreen " << input_path << '\n';
        lv_deinit();
        return 1;
    }
    lv_indev_set_display(input, display);

    riceos::Countdown countdown;
    riceos::TimerScreen timer_screen(lv_screen_active(), countdown, riceos::boot_time);
    {
        SDL_SetHint(SDL_HINT_AUDIODRIVER, "alsa");
        riceos::Chime chime{std::chrono::seconds{60}, 0.30};
        while (running) {
            const auto now = riceos::boot_time();
            if (countdown.update(now)) chime.start(now);
            chime.update(countdown.state() == riceos::Timer::State::Expired, now);
            timer_screen.refresh(now);
            lv_timer_handler();
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
    }

    lv_evdev_delete(input);
    lv_deinit();
    SDL_Quit();
}
