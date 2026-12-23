#pragma once

#include "timer.hpp"

namespace riceos {

// One countdown session. Editing and extending it are independent of the display.
class Countdown {
public:
    using Seconds = std::chrono::seconds;
    using State = Timer::State;
    using TimePoint = Timer::TimePoint;
    static constexpr Seconds maximum{99 * 3600 + 59 * 60 + 59};

    State state() const { return timer_.state(); }
    Seconds selected() const { return selected_; }
    Seconds total() const { return total_; }
    Timer::Duration remaining(TimePoint now) const {
        return state() == State::Idle ? selected_ : timer_.remaining(now);
    }

    void select(Seconds duration) {
        if (state() == State::Idle && duration >= Seconds::zero() && duration <= maximum)
            selected_ = duration;
    }

    void start(TimePoint now) {
        if (selected_ == Seconds::zero()) return;
        total_ = selected_;
        timer_.start(total_, now);
    }

    void add_minute(TimePoint now) {
        using namespace std::chrono_literals;
        const bool paused = state() == State::Paused;
        if ((!paused && state() != State::Running) || total_ + 1min > maximum) return;
        const auto left = remaining(now);
        if (left <= Timer::Duration::zero()) return;
        total_ += 1min;
        timer_.start(left + 1min, now);
        if (paused) timer_.pause(now);
    }

    void pause(TimePoint now) { timer_.pause(now); }
    void resume(TimePoint now) { timer_.resume(now); }
    void reset() { timer_.reset(); }
    [[nodiscard]] bool update(TimePoint now) { return timer_.update(now); }

private:
    Timer timer_;
    Seconds selected_{60};
    Seconds total_{60};
};

} // namespace riceos
