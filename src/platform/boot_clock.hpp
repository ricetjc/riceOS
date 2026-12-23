#pragma once

#include "../core/timer.hpp"
#include <cstdio>
#include <cstdlib>
#include <time.h>

namespace riceos {

// All timer readings share one origin and include Linux suspend time.
inline Timer::TimePoint boot_time() {
    timespec value{};
    if (clock_gettime(CLOCK_BOOTTIME, &value) != 0) {
        std::perror("CLOCK_BOOTTIME");
        std::exit(EXIT_FAILURE);
    }
    return Timer::TimePoint{std::chrono::seconds{value.tv_sec} +
                            std::chrono::nanoseconds{value.tv_nsec}};
}

} // namespace riceos
