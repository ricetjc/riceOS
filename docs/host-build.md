# Host build and tests

The countdown timer is a C++20 library without display or hardware dependencies.
It can be compiled and tested on a Linux development PC without a Joggler.

## Requirements

- A C++20 compiler and standard library (tested with GCC 14.2.0)
- CMake 3.20 or newer (tested with 3.31.6)
- Ninja

On Debian, including Debian under WSL2, install the build tools:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build
```

## Build and test

From the repository root:

```sh
cmake -S . -B build/host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/host
ctest --test-dir build/host --output-on-failure --no-tests=error
```

There are nine countdown test cases. The tests pass explicit monotonic clock
readings to the timer, rather than waiting for real time to pass. GitHub Actions
also runs these commands on Linux for pull requests and pushes to `main`.

The host build does not produce a Joggler executable or a bootable image.

## Countdown behaviour

- Starting sets a new deadline; reset clears the timer and cancels any pending
  expiry notification. Non-positive durations expire immediately.
- Pausing preserves the remaining interval; resuming sets a new deadline.
- `remaining()` reports a non-negative duration without modifying the timer.
- `update()` processes expiry and returns `true` once per completed countdown.
  A pause requested after the deadline leaves expiry available to `update()`.
- The timer uses `std::chrono::steady_clock` and does not persist state across
  power loss or process restarts.
