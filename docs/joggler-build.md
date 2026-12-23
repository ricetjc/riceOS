# Joggler build and deployment

The native Joggler timer uses the same countdown engine and LVGL interface as
the desktop simulator. Display output uses LVGL's Linux framebuffer backend,
touch uses evdev, and the completion chime uses SDL2 audio through ALSA.

This procedure was tested on Debian for OpenFrame booted from USB on the O2
Joggler. It does not install a bootable riceOS image or change internal storage.
See [USB boot and recovery](usb-boot.md).

## Cross-compile on the PC

On a Debian 13 amd64 development host (including WSL2), enable installation
of i386 libraries and install the build dependencies:

```sh
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install build-essential cmake ninja-build git file g++-i686-linux-gnu libsdl2-dev:i386
```

The cross-compiler is GCC 14.2.0 on the tested host. The toolchain definition
in `cmake/toolchains/joggler.cmake` selects the 32-bit Linux C and C++ compilers.
The SDL2 development package must be for i386.

From the repository root, configure a separate target build directory:

```sh
cmake -S . -B build/joggler -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/joggler.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DRICEOS_BUILD_JOGGLER=ON \
    -DSDL2_DIR=/usr/lib/i386-linux-gnu/cmake/SDL2
cmake --build build/joggler
file build/joggler/riceos_joggler
readelf -l build/joggler/riceos_joggler | grep interpreter
```

The first configuration fetches the pinned LVGL 9.2.2 source. The executable
should be a 32-bit x86 ELF binary with interpreter `/lib/ld-linux.so.2`.
Use different build directories for host tests, the desktop simulator and
the Joggler.

## Prepare the Joggler

Connect over SSH and install the runtime and permissions tools:

```sh
sudo apt update
sudo apt install libsdl2-2.0-0 acl
```

The tested OpenFrame user (`of`) is already a member of the `video` and
`audio` groups. Verify these permissions for the account running the timer:

```sh
id
ls -l /dev/fb0
ls -l /dev/input/by-path/
```

The tested touchscreen is the AmSC OpenPeak Touchscreen (USB ID
`04b4:1974`). Its event number can change between boots. Its stable path is
`/dev/input/by-path/pci-0000:00:1d.2-usb-0:2:1.0-event-mouse`.

Give just the application user read access to this touchscreen, preserving
the device's existing group permissions. If the account differs, replace
`of` with the intended username in the rule before installing it:

```sh
echo 'ACTION=="add|change", SUBSYSTEM=="input", KERNEL=="event*", ATTRS{idVendor}=="04b4", ATTRS{idProduct}=="1974", RUN+="/usr/bin/setfacl -m u:of:r $devnode"' | sudo tee /etc/udev/rules.d/99-riceos-touchscreen.rules
sudo udevadm verify /etc/udev/rules.d/99-riceos-touchscreen.rules
sudo reboot
```

After reconnecting over SSH, verify the named user's read permission:

```sh
getfacl /dev/input/by-path/pci-0000:00:1d.2-usb-0:2:1.0-event-mouse
```

## Transfer and run

From the repository root on the PC, replace `JOGGLER-IP` with the device's
address:

```sh
scp build/joggler/riceos_joggler of@JOGGLER-IP:~/riceos_joggler
```

On the Joggler, temporarily stop the existing OpenFrame touch shell so it
does not compete for the display and input:

```sh
chmod u+x ~/riceos_joggler
sudo systemctl stop sprite.service
~/riceos_joggler
```

Run riceOS as the ordinary user. It defaults to the stable touchscreen path
above; an alternative evdev device can be supplied as its single argument.
The audio backend defaults to ALSA. The chime repeats every 1.5 seconds for
up to 60 seconds and stops when the alert is dismissed or restarted.
Use `amixer sget Master` (from the optional `alsa-utils` package) to inspect
the device's mixer volume if the chime is too quiet.

Press Ctrl+C in SSH to stop the application. The framebuffer may retain the
last drawn image until another process draws to it.

```sh
sudo systemctl start sprite.service
```

This restores the OpenFrame touch shell. Stopping it does not disable its
automatic startup at boot. To remove the touchscreen ACL configuration,
remove only `/etc/udev/rules.d/99-riceos-touchscreen.rules` and reboot.

## Tested hardware interfaces

| Property | Observed |
| --- | --- |
| Kernel / package architecture | i686 / i386 |
| Framebuffer | `/dev/fb0`, `gma500drmfb` |
| Visible mode | 800 × 480, XRGB8888 |
| Stride / framebuffer size | 3,200 bytes / 1,536,000 bytes |
| Touch protocol | `ABS_X`, `ABS_Y`, `BTN_LEFT` |
| Touch axis ranges | X −347 to 33043, Y −632 to 33952 |
| Audio | SDL2 with ALSA, built-in speaker |

The touchscreen ranges are read and mapped to screen coordinates by LVGL's
evdev backend. They are observations, not hardcoded calibration values.
The timer, completion screen and audio were tested on the physical device
after a fresh reboot of the USB installation.
