#!/bin/sh

echo "LED script started: $(date)" >> /tmp/led-startup.log

echo "none" > /sys/class/leds/ACT/trigger

(
    while true; do
        echo "0" > /sys/class/leds/ACT/brightness
        sleep 0.25
        echo "1" > /sys/class/leds/ACT/brightness
        sleep 0.25
    done
) &

echo "LED process PID: $!" >> /tmp/led-startup.log

exit 0
