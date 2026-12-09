#!/vendor/bin/sh
# SP8096 TV Box Performance Profile (wall/PoE+ powered APQ8096 with heatsink)

soc_revision=`cat /sys/devices/soc0/revision 2>/dev/null`

function write() {
    if [ -e "$1" ]; then
        echo -n "$2" > "$1" 2>/dev/null || true
    fi
}

# Stop runtime UART log stalls immediately
write /sys/module/printk/parameters/ignore_loglevel N
if [ -e /proc/sys/kernel/printk ]; then
    echo "3 4 1 3" > /proc/sys/kernel/printk 2>/dev/null || true
fi

# Temporarily disable kernel thermal core_control while setting governors/limits
write /sys/module/msm_thermal/core_control/enabled 0

# Ensure all 4 Kryo cores are online
write /sys/devices/system/cpu/cpu0/online 1
write /sys/devices/system/cpu/cpu1/online 1
write /sys/devices/system/cpu/cpu2/online 1
write /sys/devices/system/cpu/cpu3/online 1

# LITTLE cluster (CPU 0-1): 307.2 MHz .. 1.59 GHz, cool idle + fast burst tuning
write /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor interactive
write /sys/devices/system/cpu/cpu0/cpufreq/scaling_min_freq 307200
write /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq 1593600
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/use_sched_load 1
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/use_migration_notif 1
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/above_hispeed_delay "19000 1324800:39000"
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/go_hispeed_load 85
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/timer_rate 20000
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/hispeed_freq 1113600
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/io_is_busy 1
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/target_loads "75 1113600:80 1324800:90 1478400:95"
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/min_sample_time 20000
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/max_freq_hysteresis 0
write /sys/devices/system/cpu/cpu0/cpufreq/interactive/ignore_hispeed_on_notif 0

# BIG cluster (CPU 2-3): 307.2 MHz .. 2.15 GHz, cool idle + fast burst tuning
write /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor interactive
write /sys/devices/system/cpu/cpu2/cpufreq/scaling_min_freq 307200
write /sys/devices/system/cpu/cpu2/cpufreq/scaling_max_freq 2150400
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/use_sched_load 1
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/use_migration_notif 1
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/above_hispeed_delay "19000 1632000:39000 1920000:59000"
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/go_hispeed_load 85
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/timer_rate 20000
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/hispeed_freq 1324800
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/io_is_busy 1
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/target_loads "75 1324800:80 1632000:85 1920000:95"
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/min_sample_time 20000
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/max_freq_hysteresis 0
write /sys/devices/system/cpu/cpu2/cpufreq/interactive/ignore_hispeed_on_notif 0

# Re-enable thermal core_control
write /sys/module/msm_thermal/core_control/enabled 1

# Input boost (for responsive remote/UI transitions)
write /sys/module/cpu_boost/parameters/input_boost_freq "0:1324800 2:1632000"
write /sys/module/cpu_boost/parameters/input_boost_ms 80

# HMP scheduler tuning
write /proc/sys/kernel/sched_migration_fixup 1
write /proc/sys/kernel/sched_upmigrate 88
write /proc/sys/kernel/sched_downmigrate 75
write /proc/sys/kernel/sched_freq_inc_notify 400000
write /proc/sys/kernel/sched_freq_dec_notify 400000
write /proc/sys/kernel/sched_spill_nr_run 3
write /proc/sys/kernel/sched_init_task_load 100

# Update DVR cpusets to all 4 cores
write /dev/cpuset/kernel/cpus 0-3
write /dev/cpuset/system/cpus 0-3
write /dev/cpuset/system/performance/cpus 0-3
write /dev/cpuset/system/background/cpus 0-3
write /dev/cpuset/application/cpus 0-3
write /dev/cpuset/application/performance/cpus 0-3
write /dev/cpuset/application/background/cpus 0-3

# Adreno 530 GPU: 214 MHz floor (min_pwrlevel=5), 624 MHz peak (max_pwrlevel=0)
write /sys/class/kgsl/kgsl-3d0/thermal_pwrlevel 0
write /sys/class/kgsl/kgsl-3d0/max_pwrlevel 0
write /sys/class/kgsl/kgsl-3d0/min_pwrlevel 5
write /sys/class/kgsl/kgsl-3d0/default_pwrlevel 5
write /sys/class/kgsl/kgsl-3d0/max_gpuclk 624000000
write /sys/class/kgsl/kgsl-3d0/min_clock_mhz 214
write /sys/class/kgsl/kgsl-3d0/max_clock_mhz 624
write /sys/class/kgsl/kgsl-3d0/idle_timer 80
write /sys/class/kgsl/kgsl-3d0/devfreq/governor msm-adreno-tz

# DDR / Bus DCVS tuning
for cpubw in /sys/class/devfreq/*qcom,cpubw* ; do
    write $cpubw/governor "bw_hwmon"
    write $cpubw/polling_interval 20
    write $cpubw/min_freq 1525
    write $cpubw/bw_hwmon/mbps_zones "1525 5195 11863 13763"
    write $cpubw/bw_hwmon/sample_ms 4
    write $cpubw/bw_hwmon/io_percent 30
    write $cpubw/bw_hwmon/hist_memory 20
    write $cpubw/bw_hwmon/hyst_length 10
    write $cpubw/bw_hwmon/low_power_ceil_mbps 0
    write $cpubw/bw_hwmon/low_power_io_percent 30
    write $cpubw/bw_hwmon/low_power_delay 20
    write $cpubw/bw_hwmon/guard_band_mbps 0
    write $cpubw/bw_hwmon/up_scale 250
    write $cpubw/bw_hwmon/idle_mbps 1600
done

for gpubw in /sys/class/devfreq/*qcom,gpubw* ; do
    write $gpubw/min_freq 1144
done

for mincpubw in /sys/class/devfreq/*qcom,mincpubw* ; do
    write $mincpubw/min_freq 762
done

for memlat in /sys/class/devfreq/*qcom,memlat-cpu* ; do
    write $memlat/governor "mem_latency"
    write $memlat/polling_interval 10
done

# eMMC I/O tuning (noop + 512 KB read-ahead)
write /sys/block/mmcblk0/queue/scheduler noop
write /sys/block/mmcblk0/queue/read_ahead_kb 512
write /sys/block/mmcblk0/queue/nr_requests 128
write /sys/block/mmcblk0/queue/add_random 0
write /sys/block/mmcblk0/queue/iostats 0

# SoC rev 2.1 LPM workarounds
if [ "$soc_revision" == "2.0" ]; then
  write /sys/power/wake_lock pwr_dbg
elif [ "$soc_revision" == "2.1" ]; then
  write /sys/module/lpm_levels/system/pwr/pwr-l2-gdhs/idle_enabled 0
  write /sys/module/lpm_levels/system/perf/perf-l2-gdhs/idle_enabled 0
  write /sys/module/lpm_levels/system/pwr/cpu0/fpc-def/idle_enabled N
  write /sys/module/lpm_levels/system/pwr/cpu1/fpc-def/idle_enabled N
  write /sys/module/lpm_levels/system/perf/cpu2/fpc-def/idle_enabled N
  write /sys/module/lpm_levels/system/perf/cpu3/fpc-def/idle_enabled N
fi

write /sys/module/lpm_levels/parameters/sleep_disabled N

# Signal perfd that boot has completed
setprop sys.post_boot.parsed 1
