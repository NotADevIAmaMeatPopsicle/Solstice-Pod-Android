# Audio (3.5 mm Jack) & Front HDMI Input (`TC358840`)

## 1. 3.5 mm Audio Jack (`J6 AUDIO`, WCD9335)

- **Status:** **Working** (stereo L+R verified).
- **Configuration:** Routed `SND_DEVICE_OUT_HEADPHONES` and `SND_DEVICE_OUT_LINE` to `SLIMBUS_6_RX` in `audio_platform_info.xml`, and configured `SLIM RX2 MUX` / `SLIM RX3 MUX` (`AIF4_PB`, `SLIM_6_RX Channels = Two`, `RX INT1_2 MUX = RX2`, `RX INT2_2 MUX = RX3`) in `mixer_paths_tasha.xml`.
- **Verification:** Confirmed clean 48 kHz stereo output (`440 Hz` left, `660 Hz` right, `523 Hz` both).

---

## 2. Front HDMI Input (Toshiba `TC358840`)

- **Android 15 status:** **Verified at the kernel & CLI capture layer** via RAM-booted `4.4.302-podmin+` with `CONFIG_MSMB_CAMERA=y` — live **1920×1080 UYVY** video frames (`msm_camera_v2`) and **48 kHz stereo L/R audio** (`QUAT_MI2S_TX`) both captured cleanly on hardware.
- **Mainline Linux 6.12 status:** **Working (cold-boot verified)** — sustained `1920×1080p60` (`59.98 fps`) + simultaneous 48 kHz stereo capture in [Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux) and live MJPEG/audio streaming in [OpenPod](https://github.com/NotADevIAmaMeatPopsicle/OpenPod).
- **Remaining Android 15 work:** Flash the verified camera/HDMI-in kernel to Android eMMC `boot` (optional release update) and build an Android TV viewer app / A/V presentation surface on top of the verified `msm_camera_v2` + `QUAT_MI2S_TX` pipeline.

### Hardware Wiring & Register Summary

| Component | SP8096 Hardware Configuration |
| --- | --- |
| **Bridge IC & Control Bus** | Toshiba `TC358840` (chip ID `0x0047`) on Qualcomm CCI master 0, 7-bit address `0x0f` (`0x1e` 8-bit) |
| **Power & Reset** | Always-on `vph_pwr` supply; active-low reset on `GPIO 30` (1 ms low, 30 ms high) |
| **Reference Clock** | `48 MHz` crystal (`SYS_FREQ = 0x12c0`, audio NCO `0x020c49ba` / `0x01e1b08a`, little-endian CCI writes) |
| **CSI-2 Video Link** | `TC358840` TX0 (4 data lanes, `PLLCONF = 0x303b`, `360 MHz` DDR / `720 Mbps/lane`) → `CSIPHY0 → CSID0 → ISPIF0 → VFE0 RDI0`. Lowering DDR rate from the stock `606 MHz` (`PLLCONF = 0x3264`) to `360 MHz` prevents `VFE0 RDI0` FIFO overflows. |
| **HDMI-In Audio I2S Bus** | `TC358840` I2S master wired to **`QUAT_MI2S`** (`gpio57` MCLK, `gpio58` BCLK, `gpio59` WS, `gpio60` SD0) → APQ8096 `QUAT_MI2S_TX` slave (`SND_SOC_DAIFMT_CBM_CFM`, `Q6AFE_LPASS_CLK_ID_QUAD_MI2S_EBIT`) → `MultiMedia1 Mixer QUAT_MI2S_TX` (`/dev/snd/pcmC0D0c`). Matches stock DTB `qcom,msm-dai-q6-mi2s-quat` (`qcom,msm-mi2s-slave = <1>`) and `/vendor/etc/mixer_paths_tasha.xml`. |
| **HDMI 2 Audio Out Fix** | `ADV7533` (`8-0039`) configured for 48 kHz I2S manual CTS (`N=6144`, `CTS=148500` / `0x024414`) with `Secondary MI2S Playback` DPCM backend stream name fix. |

### Kernel Patches & Userspace Tools

- **[0001-pod-secondary-mi2s.patch](../kernel/patches/0001-pod-secondary-mi2s.patch):** Configures `Secondary MI2S Playback` DPCM backend stream naming for clean `SEC_MI2S_RX` HDMI 2 audio output.
- **[0022-camera-v2-guard-lge-sensor-extensions.patch](../kernel/patches/0022-camera-v2-guard-lge-sensor-extensions.patch):** Allows Qualcomm `msm_camera_v2` (`CONFIG_MSMB_CAMERA=y`) to compile cleanly with the minimal SP8096 kernel config (tested via [kernel/scripts/check-hdmi-camera-build.sh](../kernel/scripts/check-hdmi-camera-build.sh)).
- **[0023](../kernel/patches/0023-sp8096-hdmi-cci-id-probe.patch), [0024](../kernel/patches/0024-sp8096-hdmi-reset-probe.patch), [0025](../kernel/patches/0025-sp8096-hdmi-status-probe.patch):** CCI `MSM_CCI_INIT` fallthrough fix plus opt-in chip ID (`0x0047`), GPIO 30 reset, and `SYS_STATUS` probe support.
- **[0026-adv7533-manual-cts-i2s-audio.patch](../kernel/patches/0026-adv7533-manual-cts-i2s-audio.patch):** Programs `ADV7533` 48 kHz manual CTS (`N=6144`, `CTS=148500`) automatically in `adv7533_video_on()`.
- **[0027-sp8096-quat-mi2s-tx-slave-capture.patch](../kernel/patches/0027-sp8096-quat-mi2s-tx-slave-capture.patch):** Adds `LPASS_BE_QUAT_MI2S_TX` (`msm-dai-q6-mi2s.3`) slave capture backend (`pod_quat_mi2s_be_ops`) using the unmodified stock Android DTB.
- **[0028-sp8096-pod-hdmi-cci-dev.patch](../kernel/patches/0028-sp8096-pod-hdmi-cci-dev.patch):** Exposes `/dev/pod_hdmi_cci` (`POD_CCI_RESET`, `POD_CCI_READ`, `POD_CCI_WRITE`) for userspace `TC358840` control on CCI master 0 (`0x0f`).
- **CLI capture tools (`tools/hdmi-in/`):**
  - [`tc_ctrl.c`](../tools/hdmi-in/tc_ctrl.c) — Resets `TC358840`, writes a 256-byte audio EDID (single-byte CCI writes), configures `48 MHz` refclk and `360 MHz` DDR CSI-2 TX0 (`PLLCONF=0x303b`, `VOUT_FMT=0x01`, `INIT_END=1`, `VI_MUTE=0xc0`), and triggers LP11 → HS transition.
  - [`android_hdmi_cap.c`](../tools/hdmi-in/android_hdmi_cap.c) — Drives `msm_camera_v2` (`CSIPHY0 → CSID0 → ISPIF0 → VFE0 RDI0` with `num_vfe=2`, `ISP_NATIVE_BUF_BIT`, `UPDATE_STREAM_ADD_BUFQ`, `frame_base=1`, and bitmask `VIDIOC_SUBSCRIBE_EVENT`) to capture `1920×1080` UYVY frames.
  - [`android_rec.c`](../tools/hdmi-in/android_rec.c) — Records 48 kHz stereo PCM from `/dev/snd/pcmC0D0c` via `MultiMedia1 Mixer QUAT_MI2S_TX=1`.

### Hardware Verification Results (Android 15 RAM Boot)

- **Kernel layout:** Enabling `CONFIG_MSMB_CAMERA=y` with IPA/IPA3 disabled links at image extent `0x1e79000`, safely below the `0x2000000` bootloader ceiling (`0x187000` headroom).
- **Video capture:** `msm_camera_v2` registered `/dev/media0`, `/dev/video0`, and all 12 camera subdevs (`msm_csiphy` ×3, `msm_csid` ×4, `vfe` ×2, `msm_ispif`, `msm_buf_mngr`, `msm_sensor_init`). `android_hdmi_cap` received `ISP_EVENT_SOF | VFE_RAW_0` and `ISP_EVENT_BUF_DONE`, writing an exact **4,147,200-byte** live `1920×1080` UYVY frame (decoded to PNG and verified clean full-color output with zero stride/chroma errors, overflows, or SMMU faults).
- **Audio capture:** Against a live `440 Hz` (L) / `660 Hz` (R) 48 kHz stereo HDMI source (`AU_STATUS0=0x61`, `FS=0x2`), `android_rec` captured **144,000 stereo frames (3.0 s)** with **Left `440.0 Hz` (peak `16000`, RMS `11313.3`)** and **Right `660.0 Hz` (peak `16000`, RMS `11313.3`)**.

### OEM Feature Reference & Acceptance Targets (for Future Android Viewer App)

| Feature | Target Behavior on Android 15 |
| --- | --- |
| **Wired video** | Display an unencrypted 1080p source from the front jack with correct orientation, color, cadence, and stable playback (no HDCP decryption). |
| **Signal & format changes** | Recover cleanly across cable hot-plug, source sleep/wake, and `1080p` / `720p` mode changes with a clear no-signal state. |
| **Preferred resolution** | Expose selectable `1080p`, `720p`, and `VGA` EDID profiles that renegotiate on reconnect and persist across reboots. |
| **Input audio** | Play captured stereo `QUAT_MI2S_TX` audio through the active output sink with proper A/V sync and muting when hidden or disconnected. |
| **Standard vs. Persistent view** | Support normal fullscreen/windowed presentation and docked/idle behavior alongside other apps. |

Reference OEM documentation: [appearance and usage settings](https://documentation.mersive.com/en/solstice/manage-solstice/manage-solstice-locally-with-solstice-dashboard/appearance-and-usage-settings.html), [Solstice 4.x HDMI audio release notes](https://documentation.mersive.com/en/solstice/solstice-release-notes/solstice-version-4-x-release-notes.html), and [OpenControl configuration API](https://documentation.mersive.com/en/solstice/solstice-integrations/opencontrol-api-v1-for-solstice/configuration-api-v1.html). Reference Linux driver submission: [2016 TC358840 RFC v2](https://lwn.net/Articles/706370/).
