# Solstice Pod Android

### Giving a retired Mersive Solstice Pod Gen3 (`SP8096`) a second life as a 4K Android 15 TV box — see **[Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux)** for Mainline Linux 6.12 and **[OpenPod](https://github.com/NotADevIAmaMeatPopsicle/OpenPod)** for the open-source wireless collaboration, HDMI-IN, signage & fleet suite.

Surplus **Mersive Solstice Pod Gen3 (`SP8096`)** units are everywhere right now. They are compact matte-black plastic conference-room boxes stuck on **Android 7.1.1** and a 2016 **Linux 3.18** kernel. Inside, though, sits a surprisingly capable **Snapdragon 820 (`APQ8096`)** with 4 GB RAM, 16 GB eMMC, dual HDMI outputs (native 4K@60 Hz + 1080p60), Gigabit Ethernet with PoE+, two USB 3.0 ports, QCA6174A Wi-Fi/Bluetooth, a 3.5 mm jack, and an HDMI-in capture bridge.

**Two hardware-verified OS targets:**
- **Android 15 TV (LineageOS 22.2 on Linux `4.4.302`):** Cold self-booting with 4K@60 Hz HDMI out (auto-reconnecting on hot-plug / TV input switch), Venus 4K hardware video decode, 5 GHz Wi-Fi (`ath10k_pci`), Bluetooth A2DP, Gigabit Ethernet, 3.5 mm stereo audio (`J6 AUDIO`), native **HDMI-CEC TV remote control**, Flirc IR remote, and hardware-verified `TC358840` 1080p UYVY video + 48 kHz stereo HDMI-in capture (RAM-booted kernel; Android UI presentation app pending).
- **Mainline Linux `6.12.22` LTS (Debian 12 XFCE4 Desktop & Headless Docker Server):** Now maintained in **[Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux)** (release archive [`linux-v0.1.1`](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Android/releases/tag/linux-v0.1.1)) with Adreno 530 (`Mesa freedreno FD530`), Dual HDMI, audible stereo TV HDMI audio, live 1080p60 + 48 kHz stereo HDMI-in capture (`TC358840`), Venus 4K codec, Wi-Fi, Bluetooth 4.2, Gigabit Ethernet, and Docker Engine. See **[docs/LINUX.md](docs/LINUX.md)** and [current status](#current-status) before flashing.

<p>
  <a href="https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Android/actions/workflows/ci.yml"><img src="https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Android/actions/workflows/ci.yml/badge.svg" alt="CI" height="18"></a>
  <img src="https://img.shields.io/badge/SoC-APQ8096-2274c7?style=flat" alt="SoC" height="18">
  <img src="https://img.shields.io/badge/Android-15_(4.4.302)-2ea44f?style=flat" alt="Android 15" height="18">
  <img src="https://img.shields.io/badge/Linux-6.12.22_LTS-00979d?style=flat" alt="Linux 6.12 LTS" height="18">
  <img src="https://img.shields.io/badge/Status-Hardware_Tested-orange?style=flat" alt="Status" height="18">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0_%2F_GPL--2.0-blue?style=flat" alt="License" height="18"></a>
</p>

**[Inside the box](#inside-the-box)** · **[The bring-up story](#the-bring-up-story)** · **[Software & UI](docs/SOFTWARE.md)** · **[Mainline Linux 6.12](docs/LINUX.md)** · **[Current status](#current-status)** · **[Teardown & flashing walkthrough](#teardown--flashing-walkthrough)** · **[Build your own](docs/BUILD.md)** · **[Changelog](CHANGELOG.md)** · **[Safety rules](docs/SAFETY.md)**

<p align="center">
  <img src="docs/images/solstice-pod-gen3-stock.png" alt="Mersive Solstice Pod Gen3 (SP8096) front view showing HDMI-IN and USB-C" width="460"><br>
  <img src="docs/images/solstice-pod-gen3-rear.png" alt="Mersive Solstice Pod Gen3 (SP8096) rear I/O panel: Gigabit Ethernet PoE+, 12V DC, 3.5mm audio, 2x USB 3.0, HDMI 2, HDMI 1 4K" width="460">
</p>
<p align="center"><em>Mersive Solstice Pod Gen3 (SP8096): front (HDMI-IN, USB-C) and rear (GbE PoE+, 12 V DC, 3.5 mm audio, 2× USB 3.0, HDMI 2, HDMI 1 4K)</em></p>

### Hardware specs at a glance

| Spec | Mersive Solstice Pod Gen3 (`SP8096`) |
| --- | --- |
| **Processor** | Qualcomm Snapdragon 820 (`APQ8096`), quad-core Kryo (`arm64-v8a`) |
| **GPU & Video** | Adreno 530 + Qualcomm Venus 4K hardware video decode |
| **Memory** | 4 GB LPDDR4 RAM |
| **Storage** | 16 GB internal eMMC (~9.4 GB used with Android 15 + starter TV apps) |
| **Video Out** | Dual HDMI: `HDMI 1` native 4K@60 Hz (`594 MHz` pixel clock) + `HDMI 2` 1080p60 (`ADV7533`) |
| **Video In** | Front `HDMI-IN` via Toshiba `TC358840` HDMI-to-CSI-2 bridge (`1080p` UYVY + `48 kHz` stereo capture verified) |
| **Networking** | Gigabit Ethernet with PoE+ (`atl1c`) + Dual-band 802.11ac Wi-Fi & Bluetooth (`QCA6174A / QCNFA324`) |
| **USB & Audio** | 2× rear USB 3.0, 1× front USB-C (fastboot/ADB), 3.5 mm stereo audio (`WCD9335`) |
| **OS & Kernel** | Android 15 (LineageOS 22.2, Linux `4.4.302-podmin+`) **or** Mainline Linux `6.12.22` LTS (Debian 12 Desktop / Docker Server) |

---

## Inside the box

The first surprise when you start working on a Mersive Solstice Pod Gen3 (`SP8096`): **there are no external reset or fastboot buttons anywhere on the case.** To reach the internal **`VOL-` (`S3`)** button for fastboot, or the unpopulated **`P9 UART`** (`RX`/`TX`/`GND`) serial header, you have to open the plastic shell and lift the board (`ASSY_003304_REVP2`) out. Once it's open, though, it's a really clean board to work on. Jump down to the [teardown & flashing walkthrough](#teardown--flashing-walkthrough) for the exact screws and button steps.

| Full board (`ASSY_003304_REVP2`) | APQ8096, QCA6174A Wi-Fi/BT & internal buttons |
| :---: | :---: |
| ![Full top side of the SP8096 PCB next to its internal metal heatsink block](docs/images/pcb-top-full.jpg) | ![Closeup of the APQ8096 SoC, QCNFA324 Wi-Fi/BT shield with dual coax antennas, Toshiba TC358840 HDMI-in bridge, and VOL+/VOL-/PWR buttons](docs/images/pcb-soc-wifi-hdmi.jpg) |

| Rear I/O, Gigabit Ethernet/PoE & `P9 UART` | Bench serial rig (FT232H → `P9 UART`) |
| :---: | :---: |
| ![Lower half of the SP8096 PCB showing Gigabit Ethernet, PoE module, 3.5 mm audio jack, USB 3.0 ports, and P9 UART](docs/images/pcb-io-uart-eth.jpg) | ![Purple FT232H USB-to-serial breakout wired into the SP8096 P9 UART header with an inline resistor harness](docs/images/uart-bench-rig.jpg) |

---

## The bench rig

Early kernel bring-up without serial output is guesswork, so a purple **FT232H** breakout wired into `P9 UART` provided early boot logs and crash traces. Combined with the bootloader's `fastboot boot` support (which RAM-boots an AOSP-signed kernel without touching eMMC), new kernels and `.ko` modules can be tested safely before anything is flashed—see [docs/SAFETY.md](docs/SAFETY.md) for recovery and layout-limit notes.

---

## The bring-up story

Getting a 2016-era `APQ8096` appliance all the way from stock Android 7.1.1 (Linux 3.18) to **Android 15 (LineageOS 22.2)** on **Linux 4.4.302** came down to five real-world fights:

1. **Staying under the 32 MB (`0x2000000`) bootloader wall.**
   The APQ8096 Little Kernel (`aboot`) silently refuses to boot if the uncompressed kernel + DTB crosses `0x2000000`. Starting from Qualcomm's minimal `msm_defconfig` (dropping LG phone drivers, UFS, battery/charger, NFC, touchscreens, and `cnss`) kept us safely under the ceiling, enforced automatically by `kernel/scripts/check-image-layout.py`.
2. **Pairing the right LineageOS 22.2 donors.**
   We used official LineageOS 22.2 for the **LG G5 (`h850`)** as the `MSM8996` Android 15 system/GPU/Venus base, stripped its phone-only HALs, and transplanted the official LineageOS 22.2 **Xiaomi Mi 5 (`gemini`)** QTI Wi-Fi and Bluetooth HALs so the Pod's `QCA6174A / Rome` radio had native Android 15 HALs.
3. **Finding TLMM GPIO 127 for native 4K HDMI 1.**
   HDMI 2 (`ADV7533`) came up right away at `1080p60`, while HDMI 1 (`9a0000.qcom,hdmi_tx`) looked dead. Diffing the stock DTB revealed **GPIO 127**. Driving it HIGH on boot and enabling Display 2 after boot locked straight onto **4K@60 Hz (`594 MHz` pixel clock)** on a living room TV.
4. **Ditching `qcacld-3.0` and catching a 1-line crash in `ath10k`.**
   Stock `qcacld-3.0` kept SSR-crashing on Linux 4.4.302. Switching to upstream `ath10k_pci` enumerated the card cleanly, then immediately panicked on `insmod` with a NULL pointer dereference at `0x0000001c` inside `ath10k_ce_send_nolock`.
   Turning on live `dmesg -w` led straight to `ce.c:491`: a Qualcomm CAF `WCN3990` backport had replaced `src_ring->sw_index` with `vaddr_rri_on_ddr[ce_id]` without checking `if (ar->rri_on_ddr)`. On QCA6174A PCI, `vaddr_rri_on_ddr` is `NULL`, and BMI uses Copy Engine 7 (`7 * 4 = 0x1c`). Fixing that line (`0017`), closing an edge-triggered MSI unmask race + disabling `pci_ps`/ASPM (`0018`), loading `WLAN.RM.4.4.1` (`firmware-5.bin`), and adding an 8-line `wlan.ko` shim for `/sys/module/wlan/parameters/fwpath` brought **5 GHz Wi-Fi** up at **866 Mbps Rx, 0% packet loss** alongside Bluetooth A2DP.
5. **Couch control with native HDMI-CEC (and Flirc USB).**
   We started out using a **Flirc USB Gen2** with an old **Rosewill Media Center IR remote** on the rear USB 3.0 port, which worked out of the box as native HID navigation. Then we dug into `mdss_hdmi_tx.c` and found a single `#define BLOCK_CEC` line that LG had left in their phone kernel. Deleting that one line (`0021`) brought Qualcomm's native `fb1/cec` controller right online on `HDMI 1`. Our lightweight `pod-cec-daemon` (`system/cec/pod-cec-daemon.c`) claims logical address `8` (so it doesn't collide with game consoles on `LA 4` or steal TV inputs) and turns a regular TV remote into native Android navigation over `/dev/uinput`.

---

## Current status

| Subsystem | Hardware / Driver | Status | Notes |
| --- | --- | --- | --- |
| **Boot & OS** | `APQ8096`, 4 GB RAM, 16 GB eMMC | Working | Cold self-boot into Android 15 (LineageOS 22.2) on Linux 4.4.302 |
| **GPU & 4K Decode** | Adreno 530 + Qualcomm Venus | Working | `214–624 MHz` Adreno + smooth 4K H.264/HEVC/VP9 hardware decode (prefer H.264/HEVC over AV1) |
| **HDMI 1 (4K Out)** | Native `9a0000.qcom,hdmi_tx` (GPIO 127) | Working | Verified `4096x2160@60` & `3840x2160@60` (`594 MHz`), auto-enables on hot-plug / input switch |
| **HDMI 2 (1080p Out)** | DSI0 → `ADV7533` bridge + `SEC_MI2S_RX` audio | Working | `1920x1080@60` with clean HDMI audio |
| **Wi-Fi (2.4 / 5 GHz)** | QCA6174A hw3.2 (upstream `ath10k_pci`) | Working | 5 GHz 802.11ac, auto-loaded after `sys.boot_completed=1` (`cmd wifi status` reports fallback `1 Mbps` Tx rate on Linux 4.4 `ath10k`) |
| **Bluetooth** | `QCNFA324` (`bluetooth-power.ko` + QTI HAL) | Working | Verified A2DP audio + simultaneous Wi-Fi coexistence |
| **Ethernet & USB 3.0** | Atheros `atl1c` + `6a00000.dwc3` | Working | 1000 Mbps Full Duplex; KB/mouse & Flirc USB Gen2 verified |
| **3.5 mm Audio Jack** | WCD9335 (`J6 AUDIO`, `SLIMBUS_6_RX`) | Working | Verified left + right stereo output (`RX2`/`RX3` mixer path) |
| **HDMI Input** | Toshiba `TC358840` (HDMI → CSI-2 + `QUAT_MI2S_TX`) | Verified (RAM boot) | Live 1920x1080 UYVY video (`msm_camera_v2`) + 48 kHz stereo audio (`QUAT_MI2S_TX`) verified; Android UI app pending ([notes](docs/AUDIO-AND-HDMI-IN.md)) |
| **HDMI-CEC** | `qcom,hdmi_tx` CEC (`0021`) + `pod-cec-daemon` | Working | Native TV remote navigation over HDMI 1 (`fb1/cec` -> `/dev/uinput`) |
| **Linux / Docker** | Mainline Linux `6.12.22` LTS (`Debian 12` Desktop & Server) | **Working** | Cold-boot XFCE4 desktop, Docker CE 29.10.1, live 1080p60/stereo HDMI-in capture, and 5-Pod Swarm/OpenMPI/LLM cluster ([Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux) · [guide](docs/LINUX.md) · [images](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Android/releases/tag/linux-v0.1.1)) |
| **Windows ARM64** | Experimental `APQ8096` UEFI / drivers | Work in progress | Early research only; not ready for flashing |

---

## Teardown & flashing walkthrough

Once you have built the three images (`pod44-los22-boot-signed.img`, `pod44-los22-recovery-signed.img`, `pod-los22-system.simg`) from [docs/BUILD.md](docs/BUILD.md) and have Android Platform Tools (`adb` and `fastboot`, plus the Google `Android Bootloader Interface` USB driver on Windows), getting a stock Mersive Solstice Pod Gen3 (`SP8096`) onto Android 15 takes about **5–10 minutes**:

| Step 1: Bottom cover (4 screws under the rubber feet) | Step 2: Board screws (6 screws holding the board in) |
| :---: | :---: |
| ![Underside of the Mersive Solstice Pod Gen3 with arrows pointing to the 4 rubber feet](docs/images/teardown-bottom-4-feet.jpg) | ![Underside of the SP8096 PCB with arrows pointing to the 6 board screws](docs/images/teardown-pcb-6-screws.jpg) |

1. **Take off the bottom cover (4 screws):** Unplug power and any cables, flip the Pod over, and peel back the **4 rubber feet** in the corners. Take out the 4 screws underneath and lift the bottom cover off.
2. **Pull the board out and set the aluminum block aside (6 screws):** Once the bottom cover is off, you'll see **6 screws** holding the board in place (4 in the corners and 2 in the middle, marked above). Take those out and the board is free to lift right out. That aluminum heatsink block isn't bolted to the board. It's only held on with a light layer of thermal paste, and mine fell right off while I was pulling the board out. Just set the aluminum block aside so you can see and reach the buttons on the top of the board.
3. **Hold `VOL-` (`S3`) while powering on to enter Fastboot:**
   - Plug a **USB-C data cable** into the Pod's **front USB-C port** and connect it to your PC (the rear USB 3.0 ports won't work for fastboot or ADB).
   - Find the **`VOL-` (`S3`)** button on the top side of the board, just to the right of the USB-C port (between `VOL+` and `PWR`, marked below).

   <p align="center">
     <img src="docs/images/teardown-vol-down-button.jpg" alt="Closeup of the front USB-C port and the VOL+, VOL- (S3), and PWR buttons with an arrow pointing to VOL- (S3)" width="540">
   </p>

   - **Press and hold `VOL-` (`S3`)**, plug in **12 V power** (or PoE+), keep holding it for **about 3–5 seconds**, and then let go.
   - Check that your PC sees the Pod in fastboot mode:
     ```powershell
     fastboot devices
     ```
     You should see a device ID followed by `fastboot`. *(If nothing shows up on Windows, check Device Manager for an unknown Android device and assign it the Google `Android Bootloader Interface` driver.)*
4. **Back up stock partitions and flash Android 15 (GUI with Pod Patcher, or CLI script):**
   If you haven't backed up this Pod yet, save copies of `boot`, `recovery`, `persist`, `modem`, and `bluetooth` first.

   **Option A: Use [Pod Patcher](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher) (Recommended GUI Flasher, Windows / macOS / Linux)**

   | Pod Patcher: Install & Upgrade | Pod Patcher: App Picker |
   | :---: | :---: |
   | ![Pod Patcher Install and Upgrade view](docs/images/pod-patcher-install.png) | ![Pod Patcher App Picker view](docs/images/pod-patcher-apps.png) |

   1. Download the latest single-file flasher binary from [Pod Patcher Releases](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher/releases/latest) (or build from source with `cargo build --release`). *(Because the prebuilt binaries are unsigned, Windows SmartScreen will prompt "Windows protected your PC"; click **More info -> Run anyway**. On macOS, right-click and choose **Open**. **Android 15 TV**, **Linux Desktop (Debian 12 XFCE)**, and **Linux Server (Debian 12 + Docker)** are all active; **Windows ARM64** remains work in progress.)*
   2. Launch **Pod Patcher**. The **Live Self-Checks** sidebar automatically checks `adb`/`fastboot`, your OS images, and Windows fastboot drivers. If Platform Tools are missing, click **Download Platform Tools** once to install Google's official copy automatically.
   3. Open **Paths & Settings** and point **OS Images Folder** at your built `boot`, `recovery`, and `system` images (`out/images`).
   4. *(Optional)* Open **App Picker** to pick any upstream apps you want cached (Vanilla default is just **Projectivy Launcher** and **Aptoide TV**; 31 more vetted open-source/official apps are opt-in) and click **Download Selected to APKs Folder**.
   5. With your Pod showing as `FASTBOOT` in **Connected Pods**, open **Install & Upgrade** and click **Start Clean Install / Resume**. Pod Patcher flashes `boot`, `recovery`, and `system`, formats `userdata` and `cache` as `ext4`, applies safe TV defaults (switch to **Advanced** mode in the sidebar if you want opt-in Wireless ADB, USB MTP, or granular toggles), installs your cached APKs, and runs a pass/fail verification checklist. It **never touches `persist`, `modem`, or `bt_firmware`**.

   **Option B: Windows PowerShell CLI script**
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\installer\flash-new-pod.ps1 `
     -ImagesDir .\out\images `
     -PlatformToolsDir .\platform-tools `
     -ApksDir .\out\tv-apks
   ```
   The CLI script flashes `boot`, `recovery`, and `system`, formats `userdata` and `cache` as `ext4`, reboots into Android 15, applies the TV defaults (skips setup wizard, hides the battery icon, locks landscape, hides the phone status bar, disables leftover phone apps), installs any APKs in `ApksDir`, and runs a pass/fail verification check before marking the unit done in `flash-state.json`. It is resumable (if interrupted after flashing, re-running it picks up over ADB), supports `-Batch` for flashing multiple Pods back-to-back, and **never touches `persist`, `modem`, or `bt_firmware`**, so each Pod keeps its factory MAC addresses and calibration.
5. **Put it back together and hook it up to your TV:**
   Unplug power and USB-C, set the aluminum heatsink block back onto the board (making sure the thermal paste lines up cleanly), and put the **6 board screws** back in. Snap the bottom cover back on with the **4 case screws** and press the **4 rubber feet** back in place. Plug **`HDMI 1` (the rightmost rear HDMI port)** into your 4K TV, plug a USB keyboard/mouse or **Flirc USB** receiver into one of the rear USB 3.0 ports, and power it up.

Read [installer/README.md](installer/README.md) and [docs/SAFETY.md](docs/SAFETY.md) before flashing.

---

## Documentation, credits & licensing

- **[docs/SOFTWARE.md](docs/SOFTWARE.md)**: What the Android 15 / TV UI software is, what is done so far, and UI work in progress
- **[docs/LINUX.md](docs/LINUX.md)**: Mainline Linux 6.12 LTS bring-up (Debian 12 XFCE Desktop + Docker Server, Adreno 530 `FD530`, Dual HDMI, TV HDMI audio, Venus 4K)
- **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**: Donor strategy, DTB, `ath10k_pci`, and HAL details
- **[docs/BUILD.md](docs/BUILD.md)**: Reproducible Ubuntu 24.04 / WSL2 build guide
- **[CHANGELOG.md](CHANGELOG.md)**: Release history, thermal/power tuning notes, and build fixes
- **[docs/SAFETY.md](docs/SAFETY.md)**: `0x2000000` bootloader ceiling, RAM-boot testing, and recovery notes
- **[docs/AUDIO-AND-HDMI-IN.md](docs/AUDIO-AND-HDMI-IN.md)**: Verified 3.5 mm stereo audio & `TC358840` HDMI-in capture notes
- **[docs/cluster.html](docs/cluster.html)**: 5-Pod Mainline Linux 6.12 cluster showcase (Docker Swarm, OpenMPI, `llama.cpp` RPC)
- **[NOTICE.md](NOTICE.md)**: Licensing, attribution, and what isn't stored in this repo

Big thanks to [erikb-lab/solstice-pod-gen3-androidtv](https://github.com/erikb-lab/solstice-pod-gen3-androidtv) for the initial Solstice Pod Gen3 Android TV lead and bring-up work that helped get this project started.

---

<sub>Front and rear hardware reference images are from Mersive Technologies documentation; the underside enclosure photo is adapted from public FCC filing <code>2ADCSSP8096</code>. All PCB and bench photos are original. This is an independent project unaffiliated with Mersive Technologies.</sub>
