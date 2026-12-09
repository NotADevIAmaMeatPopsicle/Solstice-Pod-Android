# Software & TV UI

> **Current state:** The Pod cold-boots straight into **Android 15 (LineageOS 22.2)** and **Projectivy Launcher** with 4K@60 Hz HDMI out, automatic hot-plug / TV input-switch reconnect, 5 GHz Wi-Fi, Bluetooth A2DP, 3.5 mm stereo audio, native HDMI-CEC TV remote control, and `msm_watchdog_v2` enabled. `TC358840` 1080p UYVY video + 48 kHz stereo HDMI-in capture is verified at the kernel/CLI layer on RAM-booted Android 15 (and cold-boot verified on Mainline Linux 6.12 in [Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux)); standalone wireless screen sharing on Android 15 works today via **[OpenPod v1.0.0](https://github.com/NotADevIAmaMeatPopsicle/OpenPod/releases/tag/v1.0.0)**, with front HDMI-IN integration planned for Phase 2.

## Live screen captures & device details

| Home screen, ready to use | Scrolling the app row |
| :---: | :---: |
| ![Projectivy Launcher home screen with Plex, Snes9x EX+, Spotify, SmartTube and Better xCloud](images/ui-home-apps.jpg) | ![Projectivy Launcher home screen scrolled to Spotify, SmartTube and Better xCloud](images/ui-home-spotify.jpg) |

| Android 15 & LineageOS 22.2 version | Custom kernel (`4.4.302-podmin+`) & build info |
| :---: | :---: |
| ![Android 15 and LineageOS 22.2 version screen on the Mersive Solstice Pod Gen3](images/ui-android15-version.png) | ![Android kernel 4.4.302-podmin+ and build number on the Mersive Solstice Pod Gen3](images/ui-kernel-version.png) |

| Internal storage (16 GB eMMC) |
| :---: |
| ![Android 15 Storage settings showing 16 GB internal eMMC on the Mersive Solstice Pod Gen3](images/ui-storage.png) |

We switched to **Projectivy Launcher** (ad-free, with a large Android TV theming and wallpaper community), hid the phone status bar (`policy_control immersive.status=*`), and disabled the 12 leftover stock phone apps (`Dialer`, `Contacts`, `Messaging`, `Calculator`, `Clock`, `Camera`, `Calendar`, `Recorder`, `Gallery`, `Music`, and old Mersive apps) so the home screen stays clean.

### Device details at a glance

| Spec | Running on the Pod |
| --- | --- |
| **Processor** | Qualcomm Snapdragon 820 (`APQ8096`), quad-core Kryo (`arm64-v8a`) |
| **GPU & Video** | Adreno 530 + Qualcomm Venus 4K hardware video decode |
| **Memory** | 4 GB LPDDR4 RAM |
| **Storage** | 16 GB internal eMMC (~9.4 GB used with Android 15 + starter TV apps) |
| **OS** | Android 15 (LineageOS `22.2-20261121-NIGHTLY-h850`) |
| **Kernel** | `4.4.302-podmin+` (with `msm_watchdog_v2` and HDMI-CEC enabled) |

## What is running under the hood

- **System base (`h850` donor):** Official LineageOS 22.2 for the **LG G5 (`h850`)**, which shares the Qualcomm `MSM8996 / APQ8096` platform (Adreno 530 GPU + Venus 4K hardware video decoder). Phone-only HALs (telephony, fingerprint, sensors, NFC, camera) are stripped out.
- **Wireless HALs (`gemini` donor):** Official LineageOS 22.2 QTI Wi-Fi and Bluetooth HALs pulled from the **Xiaomi Mi 5 (`gemini`)** so the Pod's `QCA6174A / Rome` radio speaks native Android 15 alongside our upstream `ath10k_pci` driver.
- **TV launcher & apps:** **Projectivy Launcher** runs as the default home screen, with full support for custom 4K wallpapers, icon packs, and channel rows. Optional upstream apps like `SmartTube`, `F-Droid`, and `FLauncher` install cleanly from their official releases (no APKs are bundled in this repo).
- **Remote & input (HDMI-CEC + Flirc):** Patch `0021-mdss-hdmi-tx-enable-cec.patch` brings Qualcomm's `fb1/cec` controller online on `HDMI 1`, and `system/cec/pod-cec-daemon.c` runs on logical address `8` (`Playback Device 2`), replying to `<Set Stream Path>` (`0x86`) only for our HDMI port so your TV remote works without stealing inputs from game consoles. A **Flirc USB Gen2** or any USB keyboard/mouse also works out of the box on the rear USB 3.0 ports.

## What is working today

1. **Clean self-boot into Android 15 (~98 s tuned, down from ~131 s):** Everything lives on internal eMMC (`boot`, `recovery`, `system`) with `msm_watchdog_v2` enabled (~43 s of early boot is kernel UART logging when `earlycon`/`ignore_loglevel` are set on the `boot` cmdline).
2. **Unlocked TV performance & thermal profile:** Disabling the LG G5 phone skin/battery thermal rules and tuning `init.power.sh` unlocks full Kryo (`1.59 / 2.15 GHz`) and Adreno 530 (`214–624 MHz`) boost clocks plus `noop` eMMC I/O, cutting Projectivy frame jank from `42.99%` to `5.06%`. *(Tip: toggling off Projectivy's `Settings -> Appearance -> Cards -> Focused card animation` stops its 60 FPS idle shader redraw for cooler standby.)*
3. **Automatic 4K@60 Hz HDMI hot-plug & TV input-switch reconnect:** `TLMM GPIO 127` wakes up native `HDMI 1` at `3840x2160@60` / `4096x2160@60` (`594 MHz` pixel clock), and our supervised `pod-hdmi-hotplug.sh` service checks `/sys/class/graphics/fb1/connected` and automatically re-enables the external display whenever you switch TV inputs or hot-plug the cable (`0%` CPU when disconnected).
4. **Automatic Wi-Fi, Bluetooth A2DP, and 3.5 mm stereo audio:** `init.pod.wifi.rc` loads `ath10k_pci` after `sys.boot_completed=1`, and `J6 AUDIO` delivers verified left + right stereo audio over `SLIMBUS_6_RX`. *(Note: Linux 4.4 `ath10k` does not populate `NL80211_STA_INFO_TX_BITRATE`, so `cmd wifi status` reports a static fallback `1 Mbps` Tx rate while QCA6174 firmware rate control runs at normal speed.)*
5. **Resumable, self-verifying TV installer (`installer/flash-new-pod.ps1`):** Flashes and formats cleanly (even if your folder path has spaces), skips the phone setup wizard, hides the battery icon and phone status bar (`policy_control immersive.status=*`), sets `0.5x` animations, disables UI click sounds, sets full-scale `15/15` HDMI media volume, locks landscape, disables 12 leftover phone apps, sets Projectivy Launcher as default home, and runs a pass/fail verification checklist. Pass `-Batch` to flash multiple Pods back-to-back, or re-run it to resume an interrupted unit over ADB.

## App compatibility (streaming & game streaming)

Because the Pod runs an unlocked custom Android 15 ROM without Google Android TV certification or Play Services (Widevine L3 software DRM instead of L1), open-source media and game-streaming apps run at full 4K@60 Hz hardware decode, while commercial DRM streamers have limits. No third-party APKs are bundled in this repo; users install official upstream releases or use **Aptoide TV** / **F-Droid** directly on the Pod.

| Category / App | Status | Notes |
| --- | --- | --- |
| **YouTube (SmartTube)** | Works great | Full 4K@60 Hz with Venus hardware decode, ad-free, remote-friendly (software AV1 decoders disabled by default in `patch-los22-pod-hals.sh` on `main` so apps auto-select H.264 / HEVC / VP9; on older builds pick H.264/HEVC manually) |
| **Wireless Presentation ([OpenPod](https://github.com/NotADevIAmaMeatPopsicle/OpenPod/releases/tag/v1.0.0))** | Works great | Standalone Android TV APK (`io.openpod.tv`, `v1.0.0`) with bundled Go engine, scan-and-join QR, hardware WebRTC decode, markup, signage, and MQTT |
| **Xbox Remote Play / Cloud (Better xCloud)** | Works great | Open-source Android TV app for streaming from a local Xbox or Xbox Cloud Gaming |
| **PC Game Streaming (Steam Link)** | Works great | Low-latency streaming over Gigabit Ethernet with Bluetooth or USB controllers (install Steam Link via Aptoide TV) |
| **Self-Hosted & Local Media (Plex, Jellyfin, Kodi, VLC)** | Works great | Full 4K hardware video decode; Plex installs from the official Plex download, or use Jellyfin/Kodi from upstream releases |
| **App Stores (F-Droid & Aptoide TV)** | Works great | Aptoide TV installs Android TV apps without needing Google Play Services |
| **Netflix** | Limited (L3) | Official Android TV app blocks uncertified devices; mobile/tablet APK caps at 480p/540p (Widevine L3) |
| **Max (HBO), Prime Video, Hulu, Disney+** | Limited (L3) | Typically need Play Services / microG to sign in, cap at 720p/1080p on Widevine L3, and some enforce Play Integrity checks |
| **Apple TV** | Blocked (DRM) | Requires certified Widevine L1 and Google Play Services; refuses DRM playback on unlocked custom ROMs |

## What is left on the list

- **Custom themes & streaming apps:** Projectivy is up and clean, ready for whatever custom 4K wallpapers, icon packs, and streaming apps you want to add.
- **HDMI Input (`TC358840`):** Live 1920×1080 UYVY video (`msm_camera_v2`) + 48 kHz stereo audio capture (`QUAT_MI2S_TX`) is verified on RAM-booted Android 15 (`tools/hdmi-in/`) and cold-boot verified on Mainline Linux 6.12 (`Solstice-Pod-Linux`); remaining Android work is flashing the verified kernel to eMMC and wiring it into OpenPod Phase 2 (see [docs/AUDIO-AND-HDMI-IN.md](AUDIO-AND-HDMI-IN.md)).

## Alternative OS: Mainline Linux 6.12 LTS (Debian 12)

Prefer a full Linux desktop, headless Docker server, or bare-metal ARM64 cluster instead of Android 15 TV? **Mainline Linux `6.12.22` LTS** (Debian 12 Bookworm ARM64) is hardware-verified on the SP8096 with Adreno 530 (`FD530`), Dual HDMI (Edge HDMI 1 + Middle HDMI 2 `ADV7533`), audible stereo TV HDMI audio, live `TC358840` 1080p60 + 48 kHz stereo HDMI-in capture, Venus 4K codec, Wi-Fi, Bluetooth 4.2, Gigabit Ethernet, Chromium, Docker CE + Swarm `mode=ingress`, and a verified **[5-Pod PoE+ cluster](cluster.html)**. Grab the prebuilt images from **[Release `linux-v0.1.1`](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux/releases/tag/linux-v0.1.1)** and flash or RAM-boot them with **[Pod Patcher v0.2.2](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher/releases/latest)** (which also includes the 20-item **Linux Apps & Docker** SSH picker). See **[Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux)** and **[docs/LINUX.md](LINUX.md)** for full bring-up details and live captures.
