#!/usr/bin/env bash
# Compile the Qualcomm capture pipeline against an existing Pod kernel config.
# This checks the camera objects only. It does not produce a boot image.
set -euo pipefail

if [[ $# != 3 ]]; then
    echo "Usage: bash $0 KERNEL_SOURCE BASE_CONFIG NEW_OUTPUT_DIR" >&2
    exit 2
fi

kernel=$(realpath "$1")
base_config=$(realpath "$2")
output=$(realpath -m "$3")
if [[ ! -x "$kernel/scripts/config" || ! -f "$base_config" ]]; then
    echo "Provide a Linux kernel source tree and a saved kernel config." >&2
    exit 2
fi

mkdir "$output"
cp "$base_config" "$output/.config"
export ARCH=arm64
export CROSS_COMPILE=${CROSS_COMPILE:-aarch64-linux-gnu-}
export CROSS_COMPILE_ARM32=${CROSS_COMPILE_ARM32:-arm-linux-gnueabi-}
options=(
    MEDIA_SUPPORT MEDIA_CAMERA_SUPPORT MEDIA_CONTROLLER VIDEO_DEV
    VIDEO_V4L2 V4L_PLATFORM_DRIVERS MSMB_CAMERA MSM_CAMERA_SENSOR
    MSM_CCI MSM_CSIPHY MSM_CSID MSM_ISPIF
)
for symbol in "${options[@]}"; do
    "$kernel/scripts/config" --file "$output/.config" -e "$symbol"
done

make -C "$kernel" O="$output" olddefconfig
for symbol in "${options[@]}"; do
    if ! grep -qx "CONFIG_${symbol}=y" "$output/.config"; then
        echo "Kconfig did not enable CONFIG_${symbol}; check dependencies." >&2
        exit 1
    fi
done

make -C "$kernel" O="$output" -j"${POD_JOBS:-4}" KCFLAGS=-Wno-error \
    drivers/media/platform/msm/camera_v2/
test -s "$output/drivers/media/platform/msm/camera_v2/built-in.o"

