# O2 Joggler USB boot and recovery

Debian for OpenFrame provides the development environment for riceOS. It is
not a riceOS release. The following procedure was tested on an O2 Joggler on
20 December 2026 using Windows and Raspberry Pi Imager.

## Tested image

- Upstream: [Debian for OpenFrame](https://birdslikewires.net/debian-for-openframe)
- Release: [OpenFrame Trixie v6.18.70](https://github.com/birdslikewires/openframe-linux/releases/tag/v6.18.70)
- Image: `of-ext4-1028-68-trixie-v6.18.70.img.gz`
- Debian: 13.8 (Trixie), kernel `6.18.70-openframe`, i686
- SHA-256 of the downloaded compressed image:
  `7a8a4b0c828db9c749559bd47ee7e935253070dcd1af9fb5a3fc1876fe3f6328`
- Publisher MD5: `7aeedf785b58dc1754942e62fdf0575e` (matched locally)

Keep a copy of the downloaded image for recovery. The rolling download link
was unavailable during testing; the pinned GitHub release was used instead.

## Write and boot

1. With the USB stick removed, check that the original operating system boots.
2. Download the ordinary Debian image and its `.md5` file from the upstream
   release. Do not use the internal-storage reflash system.
3. Verify the file against the publisher's checksum. In PowerShell, run the
   following commands from the directory containing the downloads, and compare
   the results with the corresponding published values:

   ```powershell
   Get-FileHash -Algorithm SHA256 .\of-ext4-1028-68-trixie-v6.18.70.img.gz
   Get-FileHash -Algorithm MD5 .\of-ext4-1028-68-trixie-v6.18.70.img.gz
   Get-Content .\of-ext4-1028-68-trixie-v6.18.70.img.gz.md5
   ```

4. Back up any files needed from the USB stick. In Raspberry Pi Imager, choose
   **Use custom** and select the downloaded `.img.gz` file. Identify the USB
   stick by its model and capacity before selecting it as storage. Skip
   Raspberry Pi-specific customisation. **Writing erases the selected disk,
   including its partitions.** Wait for writing and verification to finish.
5. Safely eject the stick. If Windows offers to format an unknown partition,
   decline.
6. Disconnect the Joggler's power, insert the stick and connect Ethernet to a
   trusted local network. Reconnect power. On the tested image, a graphical
   OpenFrame welcome screen appeared and reported an active wired connection.
7. Set a unique remote access password when prompted. Use the SSH username and
   address shown on the device to connect from the PC. For example, in
   PowerShell (replace the placeholder with the displayed address):

   ```powershell
   ssh of@<JOGGLER-IP>
   ```

   If using a default password, change it immediately with `passwd` after
   logging in. Do not expose SSH to the public internet.

## Verify storage and hardware

Run these read-only commands on the Joggler over SSH:

```sh
uname -a
cat /etc/os-release
findmnt /
lsblk -o NAME,SIZE,TYPE,FSTYPE,MOUNTPOINTS
lsblk -o NAME,SIZE,TRAN,MODEL
df -h /
cat /proc/cmdline
lscpu
free -h
cat /proc/bus/input/devices
ls -l /dev/fb* /dev/dri/ /sys/class/backlight/
```

On the tested system, the SanDisk USB disk was `sda` (57.3 GiB), with a 64 MiB
FAT boot partition mounted at `/boot` and an ext4 root partition at `/dev/sda2`.
The 980.5 MiB internal MMC disk (`mmcblk1`) had four unmounted partitions. Device
names may differ between boots or systems; identify the actual disks before
changing storage. The root filesystem already occupied the remaining USB disk
space (54 GiB available), so no manual expansion was necessary.

| Hardware or interface | Observed on the tested system |
| --- | --- |
| CPU | Intel Atom Z520, 1.33 GHz, one core and two threads, 32-bit x86, SSE2 and SSSE3 |
| Memory | 483 MiB usable RAM; 384 MiB available at the time of measurement |
| Swap | 483 MiB compressed zram |
| Touch input | `AmSC OpenPeak Touchscreen Hyup05_3`, `/dev/input/event1` in the tested session |
| Display | `/dev/fb0` and `/dev/dri/card0` present |
| Backlight | `/sys/class/backlight/openframe-bl/` present |
| Audio | Intel HDA input devices detected |

Device nodes and driver interfaces indicate hardware detection, not verified
rendering, touch accuracy, audio output or brightness control. Those functions
need separate tests. Wi-Fi boot and access have not been tested.

## Recover the original system

1. From the SSH session, run `sudo poweroff` and wait for shutdown to complete.
2. Disconnect power and remove the USB stick.
3. Reconnect power to start the original internal operating system.
4. Disconnect power again, insert the USB stick, reconnect power and boot Debian.
5. Reconnect over SSH.

This sequence was tested successfully: the original system still booted without
the stick, then Debian booted again with the stick and SSH access was restored.
If the USB installation becomes unusable, preserve any required data before
rewriting the stick with the saved known-good image. Do not reflash internal
storage as part of USB recovery.
