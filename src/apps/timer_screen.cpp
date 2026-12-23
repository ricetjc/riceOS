#include "timer_screen.hpp"
#include "../ui/theme.hpp"
#include "src/libs/tiny_ttf/lv_tiny_ttf.h"

#include <algorithm>
#include <cstdio>

namespace riceos {
namespace {
using namespace std::chrono_literals;
constexpr int units[] = {3600, 60, 1};
constexpr int limits[] = {99, 59, 59};
constexpr const char* names[] = {"Hours", "Minutes", "Seconds"};
constexpr int minutes[] = {1, 5, 10, 15, 30};

constexpr unsigned char montserrat[] = {
#include "montserrat.inc"
};

lv_font_t* dial_font(lv_obj_t* owner, int size) {
    auto* font = lv_tiny_ttf_create_data(montserrat, sizeof montserrat, size);
    if (font) {
        lv_obj_add_event_cb(owner, [](lv_event_t* event) {
            lv_tiny_ttf_destroy(static_cast<lv_font_t*>(lv_event_get_user_data(event)));
        }, LV_EVENT_DELETE, font);
    } else {
        std::fprintf(stderr, "Could not load %d px timer font, using 48 px\n", size);
    }
    return font;
}

lv_obj_t* panel(lv_obj_t* parent, int width, int height, std::uint32_t colour) {
    auto* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_bg_color(obj, lv_color_hex(colour), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

lv_obj_t* label(lv_obj_t* parent, const char* text, const lv_font_t* font,
                std::uint32_t colour, int x = 0, int y = 0) {
    auto* obj = lv_label_create(parent);
    lv_label_set_text(obj, text);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(colour), 0);
    lv_obj_align(obj, LV_ALIGN_CENTER, x, y);
    return obj;
}

void visible(lv_obj_t* obj, bool show) {
    if (show) lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

void caption(lv_obj_t* button, const char* text) {
    lv_label_set_text(lv_obj_get_child(button, 0), text);
}
} // namespace

lv_obj_t* TimerScreen::button(lv_obj_t* parent, const char* text, int x, int y,
                              int width, bool primary) {
    auto* obj = lv_button_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, width, 56);
    lv_obj_set_style_radius(obj, 4, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(primary ? theme::action : theme::raised), 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(primary ? theme::action_pressed : theme::surface),
                              LV_STATE_PRESSED);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(primary ? theme::focus : theme::outline), 0);
    lv_obj_set_style_opa(obj, LV_OPA_50, LV_STATE_DISABLED);
    label(obj, text, &lv_font_montserrat_16, theme::text);
    lv_obj_add_event_cb(obj, clicked, LV_EVENT_CLICKED, this);
    return obj;
}

TimerScreen::TimerScreen(lv_obj_t* screen, Countdown& countdown, ClockReading clock)
    : countdown_(countdown), clock_(clock), width_(lv_obj_get_width(screen)),
      height_(lv_obj_get_height(screen)), offset_((height_ - 480) / 2) {
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(theme::canvas), 0);
    header_ = panel(screen, width_, 48, theme::surface);
    label(header_, "Timer", &lv_font_montserrat_24, theme::text, 56 - width_ / 2);
    build_setup(screen);
    build_dial(screen);
    build_keypad(screen);
}

void TimerScreen::build_setup(lv_obj_t* screen) {
    setup_ = panel(screen, width_, height_ - 48, theme::canvas);
    lv_obj_set_y(setup_, 48);
    for (int i = 0; i < 3; ++i) {
        const int x = width_ / 2 - 68 + 160 * (i - 1);
        plus_[i] = button(setup_, "+", x, 16 + offset_, 136);
        values_[i] = button(setup_, "", x, 80 + offset_, 136);
        lv_obj_set_style_bg_opa(values_[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_bg_opa(values_[i], LV_OPA_COVER, LV_STATE_PRESSED);
        lv_obj_set_style_border_width(values_[i], 0, 0);
        lv_obj_set_style_text_font(lv_obj_get_child(values_[i], 0), &lv_font_montserrat_48, 0);
        label(setup_, names[i], &lv_font_montserrat_16, theme::muted, (i - 1) * 160, -64);
        minus_[i] = button(setup_, "-", x, 176 + offset_, 136);
    }
    for (int x : {-80, 80}) label(setup_, ":", &lv_font_montserrat_48, theme::muted, x, -112);
    for (int i = 0; i < 5; ++i) {
        char text[12];
        std::snprintf(text, sizeof text, "%d min", minutes[i]);
        const int step = (width_ - 20) / 5;
        presets_[i] = button(setup_, text, 16 + step * i, 264 + offset_, step - 12);
    }
    start_ = button(setup_, "Start", 16, height_ - 120, width_ - 32, true);
}

void TimerScreen::build_dial(lv_obj_t* screen) {
    dial_ = panel(screen, width_, height_ - 48, theme::canvas);
    ring_ = lv_arc_create(dial_);
    lv_obj_remove_style_all(ring_);
    lv_obj_remove_flag(ring_, LV_OBJ_FLAG_CLICKABLE);
    lv_arc_set_bg_angles(ring_, 0, 360);
    lv_arc_set_rotation(ring_, 270);
    lv_obj_set_style_arc_width(ring_, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ring_, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ring_, lv_color_hex(theme::raised), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(ring_, true, LV_PART_INDICATOR);
    static const lv_point_precise_t points[] = {{0, 16}, {16, 32}, {48, 0}};
    tick_ = lv_line_create(dial_);
    lv_line_set_points(tick_, points, 3);
    lv_obj_set_style_line_width(tick_, 5, 0);
    lv_obj_set_style_line_rounded(tick_, true, 0);
    lv_obj_set_style_line_color(tick_, lv_color_hex(theme::success), 0);
    lv_obj_align(tick_, LV_ALIGN_TOP_MID, 0, 77 + offset_);
    running_font_ = dial_font(dial_, 75);
    finished_font_ = dial_font(dial_, 84);
    for (auto& digit : digits_) {
        digit = label(dial_, "", &lv_font_montserrat_48, theme::text);
    }
    status_ = label(dial_, "", &lv_font_montserrat_24, theme::muted);
    secondary_ = button(dial_, "Reset", 16, 360, 248);
    extra_ = button(dial_, "+1 min", 16 + (width_ - 20) / 3, height_ - 120, (width_ - 20) / 3 - 12);
    primary_ = button(dial_, "Pause", 536, 360, 248, true);
}

void TimerScreen::build_keypad(lv_obj_t* screen) {
    keypad_ = panel(screen, width_, height_ - 48, theme::canvas);
    lv_obj_set_y(keypad_, 48);
    entry_ = label(keypad_, "", &lv_font_montserrat_24, theme::text, 0, -174);
    for (int i = 0; i < 10; ++i) {
        const int slot = i ? i - 1 : 10;
        char text[] = {static_cast<char>('0' + i), 0};
        keys_[i] = button(keypad_, text, width_ / 2 - 228 + slot % 3 * 156, 80 + offset_ + slot / 3 * 68, 144);
    }
    clear_ = button(keypad_, "Clear", width_ / 2 - 228, 284 + offset_, 144);
    cancel_ = button(keypad_, "Cancel", 16, height_ - 120, width_ / 2 - 22);
    accept_ = button(keypad_, "Set", width_ / 2 + 6, height_ - 120, width_ / 2 - 22, true);
    visible(keypad_, false);
}

void TimerScreen::edit(int field, int value) {
    field_ = field;
    input_ = value;
    visible(keypad_, field >= 0);
    if (field < 0) return;
    if (value < 0) lv_label_set_text_fmt(entry_, "%s  (0-%d)", names[field], limits[field]);
    else lv_label_set_text_fmt(entry_, "%s   %02d", names[field], value);
    lv_obj_set_state(accept_, LV_STATE_DISABLED, value < 0);
    for (int i = 0; i < 10; ++i)
        lv_obj_set_state(keys_[i], LV_STATE_DISABLED, value >= 0 && value * 10 + i > limits[field]);
}

void TimerScreen::clicked(lv_event_t* event) {
    auto* self = static_cast<TimerScreen*>(lv_event_get_user_data(event));
    self->handle(static_cast<lv_obj_t*>(lv_event_get_current_target(event)));
}

void TimerScreen::handle(lv_obj_t* target) {
    const auto now = clock_();
    const auto state = countdown_.state();
    const int selected = static_cast<int>(countdown_.selected().count());
    if (field_ >= 0) {
        if (target == accept_ || target == cancel_) {
            if (target == accept_) {
                const int unit = units[field_];
                countdown_.select(Countdown::Seconds{selected + (input_ - selected / unit % (limits[field_] + 1)) * unit});
            }
            edit(-1, -1);
        } else if (target == clear_) edit(field_, -1);
        else for (int i = 0; i < 10; ++i)
            if (target == keys_[i]) edit(field_, std::max(input_, 0) * 10 + i);
    } else if (state == State::Idle) {
        for (int i = 0; i < 3; ++i) {
            if (target == values_[i]) edit(i, -1);
            if (target == plus_[i] || target == minus_[i]) {
                const int value = selected / units[i] % (limits[i] + 1);
                const int delta = target == plus_[i] ? 1 : -1;
                const int next = (value + delta + limits[i] + 1) % (limits[i] + 1);
                countdown_.select(Countdown::Seconds{selected + (next - value) * units[i]});
            }
        }
        for (int i = 0; i < 5; ++i)
            if (target == presets_[i]) countdown_.select(std::chrono::minutes{minutes[i]});
        if (target == start_) countdown_.start(now);
    } else if (state == State::Expired) {
        if (target == primary_) countdown_.reset();
        if (target == secondary_) countdown_.start(now);
    } else if (target == extra_) countdown_.add_minute(now);
    else if (target == secondary_) countdown_.reset();
    else if (state == State::Running) countdown_.pause(now);
    else countdown_.resume(now);
    refresh(now);
}

void TimerScreen::show_state(State state) {
    const bool finished = state == State::Expired;
    visible(header_, !finished);
    visible(setup_, state == State::Idle);
    visible(dial_, state != State::Idle);
    if (state == State::Idle) return;

    const bool paused = state == State::Paused;
    const int diameter = finished ? 368 : 320;
    lv_obj_set_y(dial_, finished ? 0 : 48);
    lv_obj_set_height(dial_, finished ? height_ : height_ - 48);
    lv_obj_set_size(ring_, diameter, diameter);
    lv_obj_align(ring_, LV_ALIGN_TOP_MID, 0, 16 + offset_);
    lv_obj_set_style_arc_color(ring_, lv_color_hex(finished ? theme::success : theme::brand),
                               LV_PART_INDICATOR);
    visible(tick_, finished);
    lv_label_set_text(status_, finished ? "Time's up" : paused ? "Paused" : "Running");
    lv_obj_set_style_text_color(status_, lv_color_hex(finished ? theme::success : theme::muted), 0);
    lv_obj_align(status_, LV_ALIGN_TOP_MID, 0, offset_ + (finished ? 260 : 216));

    visible(extra_, !finished);
    const int width = finished ? width_ / 2 - 22 : (width_ - 20) / 3 - 12;
    const int y = height_ - (finished ? 72 : 120);
    lv_obj_set_width(secondary_, width);
    lv_obj_set_y(secondary_, y);
    lv_obj_set_width(primary_, width);
    lv_obj_set_pos(primary_, width_ - 16 - width, y);
    caption(secondary_, finished ? "Restart" : "Reset");
    caption(primary_, finished ? "Dismiss" : paused ? "Resume" : "Pause");
}

void TimerScreen::show_time(int seconds) {
    if (displayed_state_ == State::Idle) {
        for (int i = 0; i < 3; ++i) {
            lv_label_set_text_fmt(lv_obj_get_child(values_[i], 0), "%02d",
                                  seconds / units[i] % (limits[i] + 1));
        }
        lv_obj_set_state(start_, LV_STATE_DISABLED, seconds == 0);
        return;
    }

    const bool finished = displayed_state_ == State::Expired;
    const bool hours = seconds >= 3600;
    char text[16];
    std::snprintf(text, sizeof text, "%02d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    // Fixed positions keep the digits still even with a proportional font.
    constexpr int long_slots[] = {-107, -73, -45, -17, 17, 45, 73, 107};
    constexpr int short_slots[] = {-104, -44, 0, 44, 104};
    const bool layout_changed = displayed_seconds_ < 0 || hours != (displayed_seconds_ >= 3600);
    const lv_font_t* font = finished ? finished_font_ : running_font_;
    if (hours || !font) font = &lv_font_montserrat_48;
    const int centre_y = offset_ + (finished ? 194 : 152);
    for (int i = 0; i < 8; ++i) {
        auto* digit = digits_[i];
        if (layout_changed) visible(digit, hours || i >= 3);
        if (!hours && i < 3) continue;
        if (layout_changed) {
            int x = hours ? long_slots[i] : short_slots[i - 3];
            if (!hours && !finished) x = x * 9 / 10;
            lv_obj_set_style_text_font(digit, font, 0);
            lv_obj_align(digit, LV_ALIGN_TOP_MID, x, centre_y - font->line_height / 2);
        }
        if (lv_label_get_text(digit)[0] != text[i]) {
            char glyph[] = {text[i], 0};
            lv_label_set_text(digit, glyph);
        }
    }
}

void TimerScreen::refresh(Timer::TimePoint now) {
    const auto state = countdown_.state();
    if (state != displayed_state_) {
        show_state(state);
        displayed_state_ = state;
        displayed_seconds_ = -1;
    }
    const auto left = countdown_.remaining(now);
    const int seconds = static_cast<int>(std::chrono::ceil<Countdown::Seconds>(left).count());
    if (seconds != displayed_seconds_) {
        show_time(seconds);
        displayed_seconds_ = seconds;
    }
    if (state == State::Idle) return;
    const int angle = state == State::Expired ? 360 : std::clamp(
        static_cast<int>(360.0 * std::chrono::duration<double>(left).count() /
                         countdown_.total().count()), 1, 360);
    if (angle != angle_) {
        lv_arc_set_angles(ring_, 0, angle);
        angle_ = angle;
    }
    const bool at_limit = countdown_.total() + 1min > Countdown::maximum;
    if (at_limit != lv_obj_has_state(extra_, LV_STATE_DISABLED))
        lv_obj_set_state(extra_, LV_STATE_DISABLED, at_limit);
}

} // namespace riceos
