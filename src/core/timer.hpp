#pragma once

#include <chrono>

namespace riceos {

class Timer {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;

    enum class State { Idle, Running, Paused, Expired };

    void start(Duration duration, TimePoint now);
    void pause(TimePoint now);
    void resume(TimePoint now);
    void reset();

    [[nodiscard]] State state() const;
    [[nodiscard]] Duration remaining(TimePoint now) const;

    // Returns true once when the running countdown reaches its deadline.
    [[nodiscard]] bool update(TimePoint now);

private:
    State state_ = State::Idle;
    TimePoint deadline_{};
    Duration paused_remaining_{};
};

} // namespace riceos
