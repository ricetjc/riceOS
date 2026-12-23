#include "timer.hpp"
#include "countdown.hpp"

#include <cstdlib>
#include <iostream>
#include <source_location>
#include <string_view>

using riceos::Timer;
using namespace std::chrono_literals;

namespace {

constexpr Timer::TimePoint origin{};

// Unlike assert(), this check remains active in Release builds.
void check(bool condition, const char* message,
           std::source_location location = std::source_location::current()) {
    if (!condition) {
        std::cerr << location.file_name() << ':' << location.line()
                  << ": " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void idle() {
    Timer timer;
    check(timer.state() == Timer::State::Idle, "initial state is idle");
    check(timer.remaining(origin) == 0s, "idle timer has no remaining time");
    timer.pause(origin);
    timer.resume(origin);
    check(timer.state() == Timer::State::Idle, "idle timer ignores pause and resume");
    check(!timer.update(origin + 1h), "idle timer cannot expire");
}

void start() {
    Timer timer;
    timer.start(60s, origin + 100s);
    check(timer.state() == Timer::State::Running, "start enters running state");
    check(timer.remaining(origin + 100s) == 60s, "full duration at start");
    check(timer.remaining(origin + 143s) == 17s, "remaining time follows deadline");
    check(!timer.update(origin + 159s), "no notification before deadline");
}

void pause() {
    Timer timer;
    timer.start(60s, origin);
    timer.pause(origin + 1250ms);
    check(timer.state() == Timer::State::Paused, "pause enters paused state");
    check(timer.remaining(origin + 1h) == 58750ms, "pause preserves fractional remaining time");
    timer.pause(origin + 1h);
    check(timer.remaining(origin + 2h) == 58750ms, "repeated pause preserves duration");
    check(!timer.update(origin + 2h), "paused timer cannot expire");
}

void resume() {
    Timer timer;
    timer.start(60s, origin);
    timer.pause(origin + 20s);
    timer.resume(origin + 100s);
    check(timer.state() == Timer::State::Running, "resume enters running state");
    check(timer.remaining(origin + 100s) == 40s, "resume keeps paused duration");
    timer.resume(origin + 110s);
    check(timer.remaining(origin + 130s) == 10s, "resume while running does not extend timer");
    check(timer.update(origin + 140s), "resumed timer expires at new deadline");
}

void reset() {
    Timer timer;
    timer.start(10s, origin);
    timer.reset();
    check(timer.state() == Timer::State::Idle, "reset enters idle state");
    check(timer.remaining(origin) == 0s, "reset clears remaining time");
    check(!timer.update(origin + 1h), "reset cancels pending expiry");
    timer.start(10s, origin + 1h);
    timer.pause(origin + 1h + 1s);
    timer.reset();
    check(timer.remaining(origin + 2h) == 0s, "reset clears paused duration");
    timer.start(1s, origin + 2h);
    check(timer.update(origin + 2h + 1s), "timer works after reset");
    timer.reset();
    check(timer.state() == Timer::State::Idle, "reset clears expired state");
}

void expiry() {
    Timer timer;
    timer.start(10s, origin);
    check(!timer.update(origin + 9999ms), "timer has not expired before deadline");
    check(timer.remaining(origin + 10s) == 0s, "zero at exact deadline");
    check(timer.update(origin + 10s), "expiry notification at exact deadline");
    check(timer.state() == Timer::State::Expired, "expiry enters expired state");
    check(!timer.update(origin + 10s), "expiry notification is not repeated");
    check(!timer.update(origin + 11s), "later updates do not repeat notification");
}

void delayed() {
    Timer timer;
    timer.start(10s, origin);
    check(timer.remaining(origin + 30s) == 0s, "remaining time never becomes negative");
    timer.pause(origin + 30s);
    check(timer.update(origin + 30s), "late update reports expiry even after pause request");
    check(!timer.update(origin + 31s), "late expiry notification is not repeated");
}

void restart() {
    Timer timer;
    timer.start(10s, origin);
    check(timer.update(origin + 10s), "first countdown expires");
    timer.start(20s, origin + 15s);
    check(timer.remaining(origin + 15s) == 20s, "restart replaces previous deadline");
    check(timer.update(origin + 35s), "new countdown has its own notification");
    timer.start(60s, origin + 40s);
    timer.start(10s, origin + 45s);
    check(timer.update(origin + 55s), "start replaces an active countdown");
}

void countdown() {
    riceos::Countdown session;
    session.select(0s);
    session.start(origin);
    check(session.state() == Timer::State::Idle, "zero cannot start from the selector");
    session.select(5min);
    session.start(origin);
    session.pause(origin + 163s);
    session.add_minute(origin + 200s);
    check(session.state() == Timer::State::Paused, "extension preserves pause");
    check(session.remaining(origin + 300s) == 197s && session.total() == 6min, "paused extension");
    session.reset();
    check(session.remaining(origin + 300s) == 5min, "reset restores original selection");
    session.start(origin + 300s);
    session.add_minute(origin + 301s);
    check(session.remaining(origin + 302s) == 358s, "extension continues counting");
    session.add_minute(origin + 660s);
    check(session.update(origin + 661s), "extension cannot revive an expired timer");
    session.start(origin + 662s);
    check(session.remaining(origin + 662s) == 5min, "restart uses original selection");
}

void zero_duration() {
    Timer timer;
    timer.start(0s, origin);
    check(timer.update(origin), "zero duration expires immediately");
    check(!timer.update(origin), "zero duration notifies only once");
    timer.start(-1s, origin);
    check(timer.remaining(origin) == 0s, "negative duration clamps to zero");
    check(timer.update(origin), "clamped duration expires immediately");
}

} // namespace

int main(int argc, char* argv[]) {
    const struct { std::string_view name; void (*run)(); } tests[] = {
        {"idle", idle}, {"start", start}, {"pause", pause}, {"resume", resume},
        {"reset", reset}, {"expiry", expiry}, {"delayed", delayed},
        {"restart", restart}, {"zero_duration", zero_duration}, {"countdown", countdown},
    };

    if (argc == 2) {
        for (const auto& test : tests) {
            if (test.name == argv[1]) {
                test.run();
                return EXIT_SUCCESS;
            }
        }
    }
    std::cerr << "Expected a valid timer test name\n";
    return EXIT_FAILURE;
}
