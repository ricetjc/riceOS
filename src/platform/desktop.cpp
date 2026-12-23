#include "lvgl.h"
#include "src/drivers/sdl/lv_sdl_window.h"
#include "src/drivers/sdl/lv_sdl_mouse.h"
#include "../apps/timer_screen.hpp"
#include "chime.hpp"
#include "boot_clock.hpp"

#include <SDL2/SDL.h>
#include <iostream>
#include <charconv>
#include <string_view>

int main(int argc, char** argv) {
    bool portrait = false;
    int timeout = 60;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        if (arg == "--portrait") {
            portrait = true;
        } else if (arg == "--chime-seconds" && i + 1 < argc) {
            const std::string_view input{argv[++i]};
            const auto [end, error] = std::from_chars(input.begin(), input.end(), timeout);
            if (error != std::errc{} || end != input.end() || timeout < 0) {
                std::cerr << "Expected a non-negative number of seconds\n";
                return 1;
            }
        } else {
            std::cerr << "Usage: riceos_simulator [--portrait] [--chime-seconds N]\n";
            return 1;
        }
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "Could not initialise SDL: " << SDL_GetError() << '\n';
        return 1;
    }

    lv_init();

    auto* display = lv_sdl_window_create(portrait ? 480 : 800, portrait ? 800 : 480);
    if (!display) {
        std::cerr << "Could not create LVGL display\n";
        lv_deinit();
        SDL_Quit();
        return 1;
    }
    lv_sdl_window_set_title(display, "riceOS");
    lv_sdl_window_set_resizeable(display, false);

    lv_sdl_mouse_create();
    riceos::Countdown countdown;
    riceos::TimerScreen timer_screen(lv_screen_active(), countdown, riceos::boot_time);
    {
        riceos::Chime chime{std::chrono::seconds{timeout}};
        while (lv_display_get_default() != nullptr) {
            const auto now = riceos::boot_time();
            if (countdown.update(now)) chime.start(now);
            chime.update(countdown.state() == riceos::Timer::State::Expired, now);
            timer_screen.refresh(now);
            lv_timer_handler();
            SDL_Delay(5);
        }
    }

    lv_deinit();
    lv_sdl_quit();
}
