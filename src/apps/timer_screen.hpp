#pragma once

#include "timer.hpp"
#include "lvgl.h"

namespace riceos {

class TimerScreen {
public:
    explicit TimerScreen(lv_obj_t* screen);
    TimerScreen(const TimerScreen&) = delete;
    TimerScreen& operator=(const TimerScreen&) = delete;

    void refresh();

private:
    static void primary_clicked(lv_event_t* event);
    static void reset_clicked(lv_event_t* event);
    void primary_action();

    Timer timer_;
    lv_obj_t* time_label_{};
    lv_obj_t* status_label_{};
    lv_obj_t* primary_label_{};
    int displayed_seconds_ = -1;
    Timer::State displayed_state_ = Timer::State::Idle;
};

} // namespace riceos
