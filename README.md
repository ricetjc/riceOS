# riceOS

A Linux touchscreen system for the O2 Joggler. The planned interface uses
C++ and LVGL on the built-in 800 × 480 display.

## Status

Early development. The target is a USB-bootable image that leaves the original
internal installation intact. No riceOS image is available yet.

Debian for OpenFrame has been tested as a USB-booted development environment
on the Joggler. See [USB boot and recovery](docs/usb-boot.md).

The countdown timer library can be built and tested on a Linux development PC.
See [Host build and tests](docs/host-build.md).

An optional SDL desktop simulator displays the timer at 800 × 480 and supports
starting, pausing, resuming and resetting a one-minute countdown.
See [Desktop simulator](docs/host-build.md#desktop-simulator).
