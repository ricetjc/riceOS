#include "timer.hpp"

#include <algorithm>

namespace riceos {

void Timer::start(Duration duration, TimePoint now) {
    deadline_ = now + std::max(duration, Duration::zero());
    paused_remaining_ = Duration::zero();
    state_ = State::Running;
}

void Timer::pause(TimePoint now) {
    // A countdown that has reached zero must still be reported by update().
    if (state_ == State::Running && now < deadline_) {
        paused_remaining_ = deadline_ - now;
        state_ = State::Paused;
    }
}

void Timer::resume(TimePoint now) {
    if (state_ == State::Paused) {
        start(paused_remaining_, now);
    }
}

void Timer::reset() {
    state_ = State::Idle;
    paused_remaining_ = Duration::zero();
    deadline_ = TimePoint{};
}

Timer::State Timer::state() const {
    return state_;
}

Timer::Duration Timer::remaining(TimePoint now) const {
    switch (state_) {
        case State::Running:
            return std::max(deadline_ - now, Duration::zero());
        case State::Paused:
            return paused_remaining_;
        default:
            return Duration::zero();
    }
}

bool Timer::update(TimePoint now) {
    if (state_ == State::Running && now >= deadline_) {
        state_ = State::Expired;
        return true;
    }
    return false;
}

} // namespace riceos
