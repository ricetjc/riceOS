#include "timer_screen.hpp"
#include "../ui/theme.hpp"

namespace riceos {
namespace {

using namespace std::chrono_literals;
constexpr auto initial_duration = 1min;

lv_obj_t* make_label(lv_obj_t* parent, const char* text, const lv_font_t* font,
                    std::uint32_t colour) {
    auto* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(colour), LV_PART_MAIN);
    return label;
}

lv_obj_t* make_button(lv_obj_t* parent, bool primary) {
    auto* button = lv_button_create(parent);
    lv_obj_set_size(button, 176, 56);
    lv_obj_set_style_radius(button, 4, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_hex(primary ? theme::action : theme::raised), LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_hex(primary ? theme::action_pressed : theme::surface),
                              LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, lv_color_hex(primary ? theme::focus : theme::outline), LV_PART_MAIN);
    return button;
}

} // namespace

TimerScreen::TimerScreen(lv_obj_t* screen) {
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(theme::canvas), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    auto* header = lv_obj_create(screen);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header, lv_pct(100), 48);
    lv_obj_set_style_bg_color(header, lv_color_hex(theme::surface), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    auto* title = make_label(header, "Timer", &lv_font_montserrat_24, theme::text);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 16, 0);

    time_label_ = make_label(screen, "01:00", &lv_font_montserrat_48, theme::text);
    lv_obj_align(time_label_, LV_ALIGN_TOP_MID, 0, 140);
    status_label_ = make_label(screen, "Ready", &lv_font_montserrat_16, theme::muted);
    lv_obj_align(status_label_, LV_ALIGN_TOP_MID, 0, 216);

    auto* primary = make_button(screen, true);
    lv_obj_align(primary, LV_ALIGN_BOTTOM_MID, -94, -64);
    primary_label_ = make_label(primary, "Start", &lv_font_montserrat_16, theme::text);
    lv_obj_center(primary_label_);
    lv_obj_add_event_cb(primary, primary_clicked, LV_EVENT_CLICKED, this);

    auto* reset = make_button(screen, false);
    lv_obj_align(reset, LV_ALIGN_BOTTOM_MID, 94, -64);
    auto* reset_label = make_label(reset, "Reset", &lv_font_montserrat_16, theme::text);
    lv_obj_center(reset_label);
    lv_obj_add_event_cb(reset, reset_clicked, LV_EVENT_CLICKED, this);

    refresh();
}

void TimerScreen::primary_clicked(lv_event_t* event) {
    auto* self = static_cast<TimerScreen*>(lv_event_get_user_data(event));
    self->primary_action();
}

void TimerScreen::reset_clicked(lv_event_t* event) {
    auto* self = static_cast<TimerScreen*>(lv_event_get_user_data(event));
    self->timer_.reset();
    self->refresh();
}

void TimerScreen::primary_action() {
    const auto now = Timer::Clock::now();
    switch (timer_.state()) {
        case Timer::State::Idle:
        case Timer::State::Expired:
            timer_.start(initial_duration, now);
            break;
        case Timer::State::Running:
            timer_.pause(now);
            break;
        case Timer::State::Paused:
            timer_.resume(now);
            break;
    }
    refresh();
}

void TimerScreen::refresh() {
    const auto now = Timer::Clock::now();
    const bool expired = timer_.update(now);
    const auto state = timer_.state();
    const auto remaining = state == Timer::State::Idle ? initial_duration : timer_.remaining(now);
    const auto seconds = static_cast<int>(std::chrono::ceil<std::chrono::seconds>(remaining).count());

    if (seconds != displayed_seconds_) {
        lv_label_set_text_fmt(time_label_, "%02d:%02d", seconds / 60, seconds % 60);
        displayed_seconds_ = seconds;
    }

    if (expired || state != displayed_state_) {
        switch (state) {
            case Timer::State::Idle:
                lv_label_set_text(status_label_, "Ready");
                lv_label_set_text(primary_label_, "Start");
                break;
            case Timer::State::Running:
                lv_label_set_text(status_label_, "Running");
                lv_label_set_text(primary_label_, "Pause");
                break;
            case Timer::State::Paused:
                lv_label_set_text(status_label_, "Paused");
                lv_label_set_text(primary_label_, "Resume");
                break;
            case Timer::State::Expired:
                lv_label_set_text(status_label_, "Time's up");
                lv_label_set_text(primary_label_, "Start again");
                break;
        }
        lv_obj_set_style_text_color(status_label_, lv_color_hex(
            state == Timer::State::Expired ? theme::warning : theme::muted), LV_PART_MAIN);
        displayed_state_ = state;
    }
}

} // namespace riceos
