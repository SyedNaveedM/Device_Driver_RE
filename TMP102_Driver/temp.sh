#!/bin/bash

SENSOR=""

for h in /sys/class/hwmon/hwmon*; do
    if [ -f "$h/name" ] && [ "$(cat "$h/name")" = "tmp102_custom" ]; then
        SENSOR="$h/temp1_input"
        break
    fi
done

if [ -z "$SENSOR" ]; then
    echo "TMP102 sensor not found!"
    exit 1
fi

echo "Starting TMP102 temperature monitoring..."
echo "Press Ctrl+C to stop."
echo "----------------------------------------"

while true; do
    VALUE=$(cat "$SENSOR")
    TEMP=$(awk "BEGIN { printf \"%.2f\", $VALUE / 1000 }")

    echo "$(date '+%H:%M:%S') | Temperature: $TEMP °C"

    sleep 1
done
