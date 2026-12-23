# riceOS

A Linux touchscreen system for the O2 Joggler. The interface uses
C++ and LVGL on the built-in 800 × 480 display.

## Status

Early development. The target is a USB-bootable image that leaves the original
internal installation intact. No riceOS image is available yet.

Debian for OpenFrame has been tested as a USB-booted development environment
on the Joggler. See [USB boot and recovery](docs/usb-boot.md).

The countdown timer library can be built and tested on a Linux development PC.
See [Host build and tests](docs/host-build.md).

The optional SDL desktop simulator includes a duration picker, countdown
ring and full-screen completion alert at 800 × 480 or 480 × 800.
See [Desktop simulator](docs/host-build.md#desktop-simulator).

The same timer runs on the Joggler's built-in display and touchscreen with
an audible completion alert. See [Joggler build and deployment](docs/joggler-build.md).
