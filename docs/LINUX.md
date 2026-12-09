# Mainline Linux 6.12 LTS (Debian 12 Desktop & Server)

Alongside Android 15 TV, the **Mersive Solstice Pod Gen3 (`SP8096` / `APQ8096`)** boots **Mainline Linux `6.12.22` LTS** with persistent **Debian 12 (Bookworm) ARM64** root filesystems in two flavors: a full **XFCE4 Desktop** and a headless **Docker Server**. Both are selectable in **[Pod Patcher](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher)** without touching factory partitions (`persist`, `modem`, or `bt_firmware`). Kernel sources, device trees, HDMI-in capture patches, and the 5-Pod cluster guide live in **[Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux)**, and the standalone Android TV wireless collaboration app lives in **[OpenPod](https://github.com/NotADevIAmaMeatPopsicle/OpenPod)**.

## Live Screen Capture (Hardware Verified on Physical SP8096)

<p align="center">
  <img src="images/linux-desktop-hw.png" alt="Mersive Solstice Pod Gen3 running Debian 12 XFCE4 on Mainline Linux 6.12.22 LTS with Adreno 530 FD530, ADSP HDMI audio, Venus 4K, Bluetooth 4.2, Wi-Fi, and Chromium" width="760">
</p>
<p align="center"><em>Debian 12 (Bookworm) ARM64 XFCE4 running live on Mainline Linux 6.12.22 LTS over Middle HDMI 2 (1920x1080) with hardware-accelerated Adreno 530 (Mesa <code>freedreno FD530</code>), ADSP HDMI audio, Venus 4K codec, Bluetooth 4.2, QCA6174A Wi-Fi, and Chromium.</em></p>

## Download Prebuilt Images (`linux-v0.1.1`)

Grab the prebuilt images and `SHA256SUMS.txt` from **[Release `linux-v0.1.1`](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux/releases/tag/linux-v0.1.1)** and flash or RAM-boot them with **[Pod Patcher v0.2.2](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher/releases/latest)**:

- **`pod-linux612-boot-signed.img`** (`23.6 MiB`): Shared AOSP-signed Mainline Linux `6.12.22` LTS kernel + DTB + self-syncing `switch_root` initramfs.
- **`pod-linux612-desktop-rootfs.simg`** (`1.47 GiB` sparse / `2900 MiB` ext4): Debian 12 XFCE4 Desktop; sized to fit cleanly inside SP8096's `3072 MiB` eMMC `system` partition.
- **`pod-linux612-desktop-usb.img.gz`** (`598 MiB` gzipped): Write straight to a USB 3.0 drive or microSD adapter with Raspberry Pi Imager or Balena Etcher, plug into Rear USB 3.0, and RAM-boot via Pod Patcher without touching Android 15 TV on eMMC.
- **`pod-linux612-server-rootfs.simg`** (`882 MiB` sparse / `2048 MiB` ext4): Headless Debian 12 ARM64 + SSH + Docker Engine (`iptables-legacy` pre-configured).

Default login on both flavors: **`pod` / `pod`** (passwordless `sudo`). Factory partitions (`persist`, `modem`, `bt_firmware`) are never touched.

---

## Verified Hardware Status (`6.12.22` LTS)

| Subsystem | Hardware / Mainline Driver | Live Status | Notes |
| --- | --- | --- | --- |
| **Boot & Storage** | `APQ8096` LK (`fastboot boot` / eMMC `boot` + `system`) | **Working** | Self-syncing `switch_root` initramfs (`LABEL=SP8096_ROOT` USB 3.0 first → eMMC → rescue shell); ARM64 image enforced `< 0x2000000` (`4.45 MB` headroom) |
| **CPU & RAM** | 4× Kryo (`arm64`) / 3.6 GiB RAM | **Working** | Locked to `729.6 MHz` (`performance` governor, `43–46 °C`) until upstream `qcom,cpr3-msm8996-hmss-regulator` lands |
| **3D GPU** | Adreno 530 (`&gpu` + `&adreno_smmu` + Mesa `freedreno`) | **Working** | `OpenGL renderer: FD530 (Accelerated: yes)`, `/dev/dri/renderD128`, Xorg `modesetting` + `glamor` + Chromium; capped to `133–214 MHz` OPP |
| **Edge HDMI 1** | Native `9a0000.hdmi-tx` + `mdp_smmu` + TLMM GPIO 127 | **Working** | `1920x1080@60` (`148.500 MHz` exact pixel clock) |
| **Middle HDMI 2** | `994000.dsi` → `ADV7533` @ `0x39`/`0x3c` (`blsp2_i2c2`) | **Working** | `1920x1080` live on living-room TV (HPD polling mode + `vcca-supply`); dual-HDMI auto-layout via `/usr/local/bin/sp8096-display-setup.sh` |
| **HDMI Audio** | ADSP `remoteproc0` (`adsp.mbn`) + `MersiveSP8096` ALSA | **Working** | Verified audible stereo L/R 48 kHz audio on Middle HDMI 2 TV via `SECONDARY_MI2S_RX` (`gpio80/81/82`) + `0005-asoc-qcom-apq8096-mi2s-bclk.patch` + `/etc/asound.conf` (`dmix`) |
| **Front HDMI Input** | Toshiba `TC358840` → `qcom-camss` + `QUAT_MI2S_TX` | **Working** | Cold-boot verified `1920x1080p60` UYVY (`59.98 fps`, `360 MHz` CSI-2 DDR) + simultaneous 48 kHz stereo audio (`gpio57`–`gpio60`, `hw:0,2`); capture pipeline in [Solstice-Pod-Linux](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux) |
| **4K Video Codec** | Qualcomm Venus (`&venus` + `&venus_smmu` + `venus-4.2/venus.mbn`) | **Working** | `/dev/video0` (decoder) and `/dev/video1` (encoder) live with zero SMMU faults |
| **Wi-Fi** | QCA6174A hw3.2 (`ath10k_pci`, `wlp1s0`) | **Working** | `WLAN.RM.4.4.1-00309`, OTP calibration, hardware crypto |
| **Bluetooth 4.2** | QCA ROME (`hci_uart`, `hci0`, `firmware-atheros`) | **Working** | `bluez` + `blueman`, actively discovering nearby BT/BLE devices |
| **Ethernet & USB** | Atheros Gigabit (`atl1c`, `enP2p1s0`) + Rear USB 3.0 + Front USB-C `g_serial` | **Working** | SuperSpeed USB 3.0 rootfs/HID + plug-and-play `COM` serial console (`ttyGS0`) |
| **Docker & Clustering** | **Docker CE + Compose v2** (`overlay2` + `iptables-legacy` + `ip_vs` + `xt_REDIRECT`) | **Working** | Verified single-node (`Portainer CE`, `Uptime Kuma`) and [5-Pod Docker Swarm / OpenMPI / `llama.cpp` RPC cluster](cluster.html) (`mode=ingress` routing mesh, `11.8 GiB` unlocked worker eMMC) |
| **Software Reboot** | `qcom,pshold` (`restart@4ab000`, `msm-restart`) | **Working** | Clean `sudo reboot` and `sudo reboot bootloader` without manual power-cycling |

---

## The Mainline Bring-Up Fights

Getting stock Android 7.1.1 TrustZone firmware on a 2016 `APQ8096` appliance to play nicely with **Mainline Linux 6.12** came down to six real-world fixes (all kept as minimal, clean patches):

1. **Keeping TrustZone happy across all four SMMUs (`0004-iommu-arm-smmu-qcom-skip-init.patch`).**
   Stock mainline `arm-smmu` resets all SMR/S2CR registers and writes `0xffffffff` to `SMR0` during probe, which immediately trips SP8096's TrustZone XPU and hard-resets the board. Porting `qcom,skip-init` and `qcom,no-smr-check` (the exact flags used in stock Linux 4.4 `pod25.dtb`) let `mdp_smmu` (`0xd00000`), `adreno_smmu` (`0xb40000`), `venus_smmu` (`0xd40000`), and `lpass_q6_smmu` (`0x1600000`) all attach cleanly with zero faults.
2. **VRAM framebuffer ops (`0001-drm-msm-fbdev-iomem-ops.patch`).**
   A 1-word switch (`FB_GEN_DEFAULT_DEFERRED_SYSMEM_OPS` → `FB_GEN_DEFAULT_DEFERRED_IOMEM_OPS`) fixed `fb0: Framebuffer is not in virtual address space.` on the MDP5 VRAM carveout.
3. **Middle HDMI 2 (`DSI0 → ADV7533`) live TV bring-up.**
   Probing `blsp2_i2c2` (`0x75b6000`) revealed `ADV7533` at `0x39` / `0x3c`. Adding `vcca-supply = <&vreg_l28a_0p925>` on `&mdss_dsi0` and running `adv7533` in HPD polling mode (instead of edge-triggered GPIO 95 IRQ) stopped a live-TV boot hang and brought up 1080p video immediately.
4. **Getting audible stereo HDMI 2 audio out of ADSP + `ADV7533` (`0005-asoc-qcom-apq8096-mi2s-bclk.patch`).**
   Stripping DragonBoard 820c's WCD9335 SLIMbus links and `MCLK -> RX_BIAS` route registered `card 0: MersiveSP8096`. Wiring `SECONDARY_MI2S_RX` (`gpio80/81/82`) → `&adv7533`, patching `sound/soc/qcom/apq8096.c` to set `SND_SOC_DAIFMT_BP_FP | SND_SOC_DAIFMT_I2S` + `Q6AFE_LPASS_CLK_ID_SEC_MI2S_IBIT` (`1.536 MHz`), and adding `/etc/asound.conf` (`dmix` with `period_size 4096` / `buffer_size 16384`) unlocked clean stereo 48 kHz TV audio.
5. **CPU & GPU voltage ceilings without upstream CPR3.**
   Confirming against stock `pod25.dts` and live `i2cdetect` showed the external I2C buck regulators (`hl7509` / `ncp6335d`) are unpopulated on SP8096, because voltage scaling is handled by `qcom,cpr3-msm8996-hmss-regulator` (`cpr3-ctrl@99e8000`), which isn't in mainline 6.12 yet. Locking Kryo CPUs to `729.6 MHz` (`sp8096-cpufreq-cap.service`) and capping `&gpu_opp_table` to `214 MHz` keeps everything rock-solid at `43–48 °C`.
6. **Docker networking on Debian 12 (`iptables-legacy`).**
   Our minimal kernel enables legacy `CONFIG_IP_NF_IPTABLES=y` (keeping plenty of headroom under the `0x2000000` bootloader wall), while Debian 12 defaults `iptables` to `iptables-nft`. Switching both `iptables` and `ip6tables` to `-legacy` via `update-alternatives` brought `docker.service` (`overlay2` + bridge NAT) right up (baked into both the Server image and Pod Patcher's Docker provisioner).

---

## Two Flavors (Shared Kernel & Auto-Syncing Initramfs)

Both flavors share `pod-linux612-boot-signed.img` (which automatically syncs `/lib/modules/6.12.22-dirty/` onto your rootfs whenever the kernel modules change) and can be tested safely via **RAM-boot** (leaving Android 15 TV on eMMC untouched) or flashed persistently to eMMC (`boot` + `system` only) via **[Pod Patcher](https://github.com/NotADevIAmaMeatPopsicle/Pod-Patcher)**:

- **Linux Desktop (`Debian 12 XFCE4`):** Full desktop with LightDM auto-login (`pod` / `pod`), Mesa `freedreno` (`FD530`), Chromium, NetworkManager, Bluetooth (`blueman`), ALSA `dmix` HDMI audio, SSH, and `ttyGS0` serial console.
- **Linux Server (`Debian 12 + Docker`):** Headless Debian 12 ARM64 (`sp8096-server`) with SSH, NetworkManager, QCA6174A Wi-Fi + Bluetooth, Venus 4K, and official **Docker CE + Compose v2** (`docker compose`) pre-installed. See [Solstice-Pod-Linux `docs/CLUSTER.md`](https://github.com/NotADevIAmaMeatPopsicle/Solstice-Pod-Linux/blob/main/docs/CLUSTER.md) and [docs/cluster.html](cluster.html) for multi-Pod PoE+ clustering.
- **Linux Apps & Docker Stack Picker in Pod Patcher:** Select **Linux Desktop** or **Linux Server** in Pod Patcher and open the **Linux Apps & Docker** tab to push curated APT apps (`Chromium`, `VLC`, `Kodi`, `RetroArch`, `Tailscale`, `Cockpit`, `Syncthing`) and 1-click Docker Compose stacks (`Portainer CE`, `Uptime Kuma`, `Home Assistant`, `Jellyfin` with `/dev/dri` + Venus 4K passthrough, `Homepage`, `FileBrowser`, `Watchtower`) directly to `~/stacks/` over SSH.
