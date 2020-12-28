#!/bin/sh

if [ $1 = "start" ]; then
    if [ ! -n "$2" ]; then
        echo "start shell watchdog"
        sh /etc/init.d/S05watchdog.sh start --bg &
    else
        if [ $2 = "--bg" ]; then
            count=0
            while true; do
                sleep 2
                num=$(ps -ef | grep "xassets" | grep -v "grep" | wc -l)
                if [ $num -lt 2 ]; then
                    count=$(expr $count + 1)
                    if [ $count -gt 30 ]; then
                        reboot
                        reboot
                    fi
                else
                    count=0
                fi
            done
        fi
    fi
fi
