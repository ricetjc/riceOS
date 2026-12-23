#pragma once

#include "countdown.hpp"
#include "lvgl.h"
#include <array>

namespace riceos {

class TimerScreen {
public:
    using ClockReading = Timer::TimePoint (*)();
    TimerScreen(lv_obj_t* screen, Countdown& countdown, ClockReading clock);
    TimerScreen(const TimerScreen&) = delete;
    TimerScreen& operator=(const TimerScreen&) = delete;
    void refresh(Timer::TimePoint now);

private:
    using State = Timer::State;
    static void clicked(lv_event_t* event);
    void handle(lv_obj_t* target);
    lv_obj_t* button(lv_obj_t* parent, const char* text, int x, int y, int width,
                     bool primary = false);
    void build_setup(lv_obj_t* screen);
    void build_dial(lv_obj_t* screen);
    void build_keypad(lv_obj_t* screen);
    void show_state(State state);
    void show_time(int seconds);
    void edit(int field, int value);

    Countdown& countdown_;
    ClockReading clock_;
    int width_, height_, offset_;
    lv_obj_t *header_, *setup_, *dial_, *ring_, *tick_, *status_, *keypad_, *entry_;
    lv_obj_t *start_, *primary_, *secondary_, *extra_, *cancel_, *accept_, *clear_;
    std::array<lv_obj_t*, 3> plus_, minus_, values_;
    std::array<lv_obj_t*, 5> presets_;
    std::array<lv_obj_t*, 8> digits_;
    lv_font_t* running_font_{};
    lv_font_t* finished_font_{};
    std::array<lv_obj_t*, 10> keys_;
    int field_ = -1;
    int input_ = -1;
    int displayed_seconds_ = -1;
    int angle_ = -1;
    State displayed_state_ = State::Expired;
};

} // namespace riceos
