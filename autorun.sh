#!/bin/sh

BOOTTIME=30
UDIR=/media/BOOT



if [ $# -eq 0 ];then
    UPTIME=`cat /proc/uptime | awk -F '.' '{print $1}'`
    if [[ $UPTIME -gt $BOOTTIME ]];then
         nohup sh $UDIR/autorun.sh start > /dev/null &
    fi
elif [ $# -eq 1 ] ;then

    for i in $UDIR/S??* ;do

        # Ignore dangling symlinks (if any).
        [ ! -f "$i" ] && continue

        case "$i" in
        *.sh)
            # Source shell script for speed.
            (
            trap - INT QUIT TSTP
            set start
            . $i
            )
            ;;
        *)
            # No sh extension, so fork subprocess.
            $i start
            ;;
        esac
    done
fi



