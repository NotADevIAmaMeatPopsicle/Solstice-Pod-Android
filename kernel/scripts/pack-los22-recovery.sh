#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
POD_WORK="${POD_WORK:-$PWD/work}"
POD_OUT_DIR="${POD_OUT_DIR:-$PWD/out/images}"
REC_DIR="${POD_REC_DIR:-$POD_WORK/los22-rec-ramdisk}"
REC_RAMDISK_RAW="${POD_REC_RAMDISK_RAW:-$POD_WORK/h850-recovery-ramdisk.raw}"
mkdir -p "$REC_DIR" "$POD_OUT_DIR"

if [ -f "$REC_RAMDISK_RAW" ]; then
  (
    cd "$REC_DIR"
    rm -rf *
    xz -dc "$REC_RAMDISK_RAW" | cpio -idmu
  )
fi

IMG="${POD_OUT:-$POD_WORK/build-pod-minimal}/arch/arm64/boot/Image.gz"
DTB="${POD_DTB_OUT:-$POD_WORK/dt-analysis/v5-dtb/pod-diagnostic.dtb}"
STOCK="${POD_STOCK_BOOT:-$POD_OUT_DIR/boot-backup.img}"
OUT_DIR="${POD_PACK_DIR:-$POD_WORK/packing-validation}"
mkdir -p "$OUT_DIR"
RAMDISK="$OUT_DIR/los22-pod-recovery-ramdisk.gz"
OUT_U="$OUT_DIR/pod44-los22-recovery-unsigned.img"
OUT_S="$OUT_DIR/pod44-los22-recovery-signed.img"
EXTRA_CMDLINE="console=ttyMSM0,115200n8 earlycon=msm_serial_dm,0x075b0000 ignore_loglevel androidboot.selinux=permissive androidboot.boot_devices=soc/7464900.sdhci loop.max_part=7"

echo "=== Patching recovery ramdisk for SP8096 (eMMC + 7600000.dwc3) ==="
# 1. Remove LG-only sns/drm/mpt partitions from recovery.fstab if present
for fstab in "$REC_DIR/system/etc/recovery.fstab" "$REC_DIR/etc/recovery.fstab"; do
  if [ -f "$fstab" ]; then
    sed -i '/\/by-name\/sns /d; /\/by-name\/drm /d; /\/by-name\/mpt /d' "$fstab"
  fi
done

# 2. Switch UFS -> eMMC in prop.default and set sys.usb.controller=7600000.dwc3
for prop in "$REC_DIR/prop.default" "$REC_DIR/default.prop"; do
  if [ -f "$prop" ]; then
    sed -i 's/624000\.ufshc/7464900.sdhci/g' "$prop"
    if grep -q '^sys\.usb\.controller=' "$prop"; then
      sed -i 's/^sys\.usb\.controller=.*/sys.usb.controller=7600000.dwc3/' "$prop"
    else
      echo 'sys.usb.controller=7600000.dwc3' >> "$prop"
    fi
  fi
done

# 3. Ensure init.recovery.qcom.rc sets sys.usb.controller=7600000.dwc3 on init
if [ -f "$REC_DIR/init.recovery.qcom.rc" ] && ! grep -q '7600000\.dwc3' "$REC_DIR/init.recovery.qcom.rc"; then
  cat >> "$REC_DIR/init.recovery.qcom.rc" <<'RC'

on init
    setprop sys.usb.controller 7600000.dwc3
RC
fi

echo "=== Checking ARM64 layout (< 0x2000000 DTB limit) ==="
python3 "$REPO_ROOT/kernel/scripts/check-image-layout.py" "$IMG" "$DTB" --boot-header "$STOCK"

echo "=== Repacking LineageOS 22.2 recovery ramdisk (gzip) ==="
(cd "$REC_DIR" && find . | cpio -o -H newc --quiet | gzip -9 > "$RAMDISK")

KEY="${VERITY_KEY:-$(find "$OUT_DIR" -maxdepth 2 \( -name '*verity*.pem' -o -name '*.pem' \) | head -n 1)}"
PACK_SCRIPT="${POD_PACK_SCRIPT:-$REPO_ROOT/kernel/scripts/pack-pod-boot.py}"
echo "=== Packing & signing LineageOS 22.2 recovery image ==="
VERITY_KEY="$KEY" POD_EXTRA_CMDLINE="$EXTRA_CMDLINE" \
  python3 -I "$PACK_SCRIPT" \
  "$IMG" "$DTB" "$STOCK" "$RAMDISK" "$OUT_U" "$OUT_S"

python3 "$REPO_ROOT/kernel/scripts/verify-packed-diagnostic.py" \
  "$OUT_S" "$IMG" "$DTB" "$RAMDISK" "$STOCK" --extra-cmdline "$EXTRA_CMDLINE"

cp "$OUT_S" "$POD_OUT_DIR/pod44-los22-recovery-signed.img"
sha256sum "$RAMDISK" "$POD_OUT_DIR/pod44-los22-recovery-signed.img"
echo "=== DONE: staged $POD_OUT_DIR/pod44-los22-recovery-signed.img ==="
