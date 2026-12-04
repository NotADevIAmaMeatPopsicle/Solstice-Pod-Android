# Safety & Recovery Notes

The Mersive Solstice Pod Gen3 (`SP8096`) has **no external reset or fastboot buttons** on its enclosure. If a flashed `boot` image hangs before `adbd` starts, entering fastboot requires opening the case to hold the internal **`S3` (`VOL-`)** tactile button on the PCB during power-on.

## Key Precautions for Flashing & Kernel Development

1. **Back up stock partitions first:** Before modifying a Pod, save backups of `boot`, `recovery`, `persist`, `modem`, and `bluetooth` to local storage. Avoid overwriting `persist`, `modem`, or `bluetooth` with another unit's backup, as they hold factory calibration and radio data.
2. **Stay below the `0x2000000` bootloader ceiling:** The APQ8096 Little Kernel (`aboot`) silently refuses to boot if the uncompressed kernel + DTB crosses `0x2000000` (32 MB). Verify new builds with:
   - `kernel/scripts/check-image-layout.py`
   - `kernel/scripts/verify-packed-diagnostic.py`
3. **Test custom kernels via `fastboot boot` (RAM boot) first:** Booting an untested kernel or DTB into RAM lets you confirm `adb root` and subsystem behavior without touching eMMC. If a RAM-booted kernel panics, power-cycling automatically returns to the known-good `boot` partition.
4. **Defer new kernel modules until `sys.boot_completed=1`:** Test experimental `.ko` modules manually from `/data/local/tmp/` over `adb root` while watching `dmesg -w`, and keep production module loading under `on property:sys.boot_completed=1` rather than `on boot` so `adbd` remains reachable if a driver faults.
5. **Hardware watchdog (`msm_watchdog_v2`):** Kept enabled in release builds so a kernel hang reboots automatically; pass `watchdog_v2.enable=0` only when debugging early-boot hangs over `P9 UART`.
