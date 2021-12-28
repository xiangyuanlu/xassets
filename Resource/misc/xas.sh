#!/bin/sh
sleep 60
while true
do
    pids=`ps -ef | grep xassets | grep -v grep|awk '{print $1}'`
    echo "pids=$pids"
    if [ "$pids" = "" ]; then
		echo -n $(date +"%y-%m-%d %H:%M:%S") " restart xassets " >> /home/xbrother/data/xassetsMlog.txt
		echo  >> /home/xbrother/data/xassetsMlog.txt
		/xbrother/app/xassets/xassets &
		sleep 10
    else
        echo "xassets has started"
		sleep 10
    fi
done
