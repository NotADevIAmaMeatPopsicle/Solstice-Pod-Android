#!/system/bin/sh
# Auto-enable external HDMI displays on boot, hot-plug, or TV input switch.
# Only polls dumpsys display when fb1 reports connected (or on state change / 15s refresh).

last_conn=""
ticks=0

while true; do
    conn=$(cat /sys/class/graphics/fb1/connected 2>/dev/null || echo 0)
    if [ "$conn" = "1" ]; then
        if [ "$last_conn" != "1" ] || [ "$ticks" -ge 5 ]; then
            ticks=0
            ids=$(/system/bin/dumpsys display 2>/dev/null \
                | /system/bin/grep -o 'DisplayViewport{type=EXTERNAL, valid=true, isActive=false, displayId=[0-9]*' \
                | /system/bin/sed 's/.*displayId=//')
            for id in $ids; do
                if [ -n "$id" ]; then
                    /system/bin/cmd display enable-display "$id" >/dev/null 2>&1
                    /system/bin/wm fixed-to-user-rotation -d "$id" enabled >/dev/null 2>&1
                    /system/bin/wm user-rotation -d "$id" lock 0 >/dev/null 2>&1
                fi
            done
        else
            ticks=$((ticks + 1))
        fi
    else
        ticks=0
    fi
    last_conn="$conn"
    sleep 3
done
