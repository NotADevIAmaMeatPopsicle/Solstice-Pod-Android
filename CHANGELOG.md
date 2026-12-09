# Changelog

All notable changes to **Solstice Pod Android** (`SP8096` / Mersive Solstice Pod Gen3) are documented in this file.

## [Unreleased]

### Fixed
- **Automatic Hardware Video Codec Negotiation (`system/scripts/patch-los22-pod-hals.sh`):** Disabled Android 15's CPU software AV1 decoders (`c2.android.av1-dav1d.decoder` and `c2.android.av1.decoder` via `update="true" enabled="false"` in `media_codecs_google_c2_video.xml`) so streaming apps like SmartTube and Plex automatically select Qualcomm Venus hardware H.264/HEVC/VP9 decode instead of stuttering on software AV1.
- **Full-Scale Default HDMI Media Volume (`system/scripts/patch-los22-pod-hals.sh`, `installer/flash-new-pod.ps1`):** Set `ro.config.media_vol_default=15` in vendor `build.prop` and `cmd media_session volume --stream 3 --set 15` during provisioning so fresh TV installs output full-scale `0 dB` HDMI audio instead of the phone donor's `5/15` (`-33 dB`) default.
- **No-RIL / Cellular Silence (`system/scripts/patch-los22-pod-hals.sh`):** Added `ro.radio.noril=yes` and removed the 3 donor cellular telephony permission XMLs (`gsm`, `cdma`, `verizon`), eliminating `com.android.phone` ANRs and `IRadio`/`IFactory` binder storms on boot.
- **Zero-Spam HDMI Hot-Plug Polling (`system/scripts/pod-hdmi-hotplug.sh`):** Poll `/sys/class/switch/hdmi/state` before falling back to `/sys/class/graphics/fb1/connected`, eliminating repeated `hdmi_tx_sysfs_rda_connected` `dmesg` spam.

## [v0.2.0] - 2026-12-08

### Added
- **Boot & Recovery Packing Scripts in Tree:**
  - Added `kernel/scripts/pack-pod-boot.py` (adapted from `erikb-lab/solstice-pod-gen3-androidtv`) and updated `kernel/scripts/pack-los22-boot.sh` to invoke it directly inside the repo.
  - Added `kernel/scripts/pack-los22-recovery.sh` to patch LineageOS 22.2 `h850` recovery ramdisks for `SP8096` eMMC (`7464900.sdhci`) and USB (`7600000.dwc3`) and produce verified `pod44-los22-recovery-signed.img` images.
- **Thermal & Power Performance Profile (hardware-verified on physical SP8096 hardware):**
  - Added `system/etc/thermal-engine-8996.conf`, disabling 12 smartphone skin/battery/eMMC/camera/LCD mitigation rules (`SKIN_MSM_THERM_*`, `SKIN_EMMC_THERM_*`, `EMMC_THERM_*`, `AFFINITY_MONITOR`) that previously capped LITTLE at `1190.4 MHz`, BIG at `1478.4 MHz`, and Adreno 530 GPU at `133 MHz`, replacing them with `quiet_therm` board guards (`68 °C` CPU / `65–74 °C` GPU) and `250 ms` `SS-CPUS-ALL` / `SS-GPU` / `SS-POPMEM` loops (`75 °C` set point / `65 °C` clear).
  - Added `system/bin/init.power.sh` unlocking full Kryo clocks (`307.2–1593.6 MHz` LITTLE, `307.2–2150.4 MHz` BIG) with cool-idle / fast-burst `interactive` parameters (`max_freq_hysteresis=0`, `go_hispeed_load=85`, `input_boost_ms=80`), Adreno 530 `214–624 MHz` (`msm-adreno-tz`, `thermal_pwrlevel=0`), DDR bus DCVS, and eMMC `noop` scheduler with `512 KB` read-ahead (`+20%` uncached / `+27%` cached sequential read).
  - Verified on physical `SP8096` hardware: clean reboot reduced from `131.09 s` to `98.01 s` (`-33.08 s`), Projectivy UI jank dropped from `42.99%` to `5.06%` (`p90` `113 ms -> 30 ms`), cold app launches improved `12–23%` (`Settings`, `SmartTube`, `Plex`), with full 60 s 4-core SHA-256 and 30 s UI composition stress tests completing with `0` crashes and `0` hash errors.
- **Boot & Idle Overhead Reduction (`system/init/init.pod.wifi.rc`, `system/scripts/pod-hdmi-hotplug.sh`, `installer/flash-new-pod.ps1`):**
  - Unbind phantom `soc:qcom,bcl` battery current limiter on boot, reset stale boot-time `cpu_min_freq` floors on `sys.boot_completed=1`, disable runtime UART `ignore_loglevel`, and stop unused cellular/modem/sensor daemons (`qcrild*`, `loc_launcher`, `vendor.cnd`, `dpmQmiMgr`, `dpmd`, `vendor.sensor-sh`).
  - Gate `pod-hdmi-hotplug.sh` behind `/sys/class/graphics/fb1/connected` so HDMI hot-plug polling uses `0%` CPU when HDMI 1 is disconnected.
  - Set `0.5x` UI animation scales and disable `sound_effects_enabled` during TV provisioning.

### Fixed
- **Kernel Patch Cleanliness (`0018`, `0019`, `0020`):** Regenerated patches `0018-ath10k-pci-msi-race-no-aspm-nops.patch`, `0019-btpower-extldo-and-btfm-slim-guard.patch`, and `0020-cfg80211-band-compat-macros.patch` directly against `LineageOS/android_kernel_lge_msm8996` (`9448843df28073c841f8bc80bc296e43a98818ed`) so all `0001`–`0028` patches apply cleanly with `git apply`.
- **System Image Patcher Sync (`system/scripts/patch-los22-pod-hals.sh`):** Fixed `firmware-4.bin` -> `firmware-5.bin` (with `firmware-6.bin` -> `firmware-5.bin` fallback), included `wlan.ko`, replaced the stale inline `init.pod.wifi.rc` heredoc with `system/init/init.pod.wifi.rc`, disabled crash-looping `vendor.sensor-sh` and `loc_launcher`, and added installation of `thermal-engine-8996.conf`, `init.power.sh`, `pod-hdmi-hotplug.sh`, and `pod-cec-daemon`.
- **Documentation & Status Updates:** Updated `docs/BUILD.md`, `docs/SOFTWARE.md`, `docs/software.html`, `README.md`, and `installer/README.md` with exact tested kernel revision, `0003`–`0012` patch-numbering clarification, actual boot times (`~98 s` tuned), H.264/HEVC vs. AV1 hardware-decode guidance, and the Linux 4.4 `ath10k` `cmd wifi status` Tx link-speed reporting note.

---

## [2026-12-02 – 2026-12-03] HDMI-IN Verification, Audio Fix & Site Refresh

### Added
- Hardware-verified `TC358840` front HDMI-IN capture (`1920x1080` UYVY video via `msm_camera_v2` + `48 kHz` stereo audio via `QUAT_MI2S_TX`) on RAM-booted Android 15 (`0022`–`0028` patches and `tools/hdmi-in/`).
- `ADV7533` manual CTS 48 kHz I2S HDMI 2 audio patch (`0026`) and `Secondary MI2S Playback` DPCM backend fix (`0001`).
- 5-Pod Mainline Linux 6.12 cluster showcase (`docs/cluster.html`), DCO CI workflow, and links to [Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux) and [OpenPod](https://github.com/NotADevIAmaMeatPopsicle/OpenPod).

### Changed
- Renamed project branding to **Solstice Pod Android** and updated status tables across `README.md`, `docs/SOFTWARE.md`, `docs/index.html`, and `docs/software.html`.

---

## [linux-v0.1.1] – 2026-11-28

### Added
- Prebuilt Mainline Linux `6.12.22` LTS images (Debian 12 XFCE4 Desktop & Headless Docker CE + Compose v2 Server) with `SHA256SUMS.txt` and Pod Patcher `v0.2.1` support.
- Hardware-verified Adreno 530 (`Mesa freedreno FD530`), Dual HDMI, TV HDMI audio, Venus 4K decode, Wi-Fi, Bluetooth 4.2, Gigabit Ethernet, and Docker Engine (`iptables-legacy`).

---

## [linux-v0.1.0] – 2026-11-27

### Added
- Initial prebuilt Mainline Linux `6.12.22` LTS release images and documentation (`docs/LINUX.md`) alongside Pod Patcher `v0.2.0` Linux Apps & Docker Stack Picker.

---

## [v0.1.0] – 2026-11-26

### Added
- **Initial Android 15 TV (LineageOS 22.2 on Linux `4.4.302-podmin+`) port for SP8096:**
  - Cold self-booting kernel + DTB staying under the `0x2000000` (`32 MB`) `aboot` layout ceiling (`check-image-layout.py` & `verify-packed-diagnostic.py`).
  - Native 4K@60 Hz `HDMI 1` (`TLMM GPIO 127`) with automatic hot-plug / input-switch recovery (`pod-hdmi-hotplug.sh`) and `1080p60` `HDMI 2` (`ADV7533`).
  - Upstream `ath10k_pci` 5 GHz Wi-Fi (`0017`, `0018`, `wlan.ko` shim) + QCA6174A Bluetooth A2DP (`bluetooth-power.ko`, `gemini` QTI HALs), Gigabit Ethernet (`atl1c`), USB 3.0, and 3.5 mm stereo audio (`WCD9335` / `SLIMBUS_6_RX`).
  - Native HDMI-CEC TV remote control (`0021-mdss-hdmi-tx-enable-cec.patch` + `pod-cec-daemon` on logical address `8` with `Set Stream Path` / `Routing Change` handling) and `msm_watchdog_v2`.
  - Projectivy Launcher TV setup (landscape lock, hidden battery icon & status bar, 12 phone/Mersive apps disabled) and resumable batch PowerShell installer (`installer/flash-new-pod.ps1`).
  - Standalone cross-platform GUI flasher spun out to [Pod-Patcher](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher) (`v0.1.0` / `v0.1.1`).
  - Teardown walkthrough, `VOL-` (`S3`) fastboot guide, GitHub Pages site (`docs/index.html`, `docs/software.html`), and App Compatibility table.
