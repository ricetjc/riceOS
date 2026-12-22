#include "lvgl.h"
#include "src/drivers/sdl/lv_sdl_window.h"
#include "src/drivers/sdl/lv_sdl_mouse.h"
#include "../apps/timer_screen.hpp"

#include <SDL2/SDL.h>
#include <iostream>

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "Could not initialise SDL: " << SDL_GetError() << '\n';
        return 1;
    }

    lv_init();

    auto* display = lv_sdl_window_create(800, 480);
    if (!display) {
        std::cerr << "Could not create LVGL display\n";
        lv_deinit();
        SDL_Quit();
        return 1;
    }
    lv_sdl_window_set_title(display, "riceOS");
    lv_sdl_window_set_resizeable(display, false);

    lv_sdl_mouse_create();
    riceos::TimerScreen timer_screen(lv_screen_active());

    while (lv_display_get_default() != nullptr) {
        timer_screen.refresh();
        lv_timer_handler();
        SDL_Delay(5);
    }

    lv_deinit();
    lv_sdl_quit();
}
