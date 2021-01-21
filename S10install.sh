#!/bin/sh


UDIR=/media/BOOT


echo 1 > /sys/class/gpio/gpio10/value

# kill xassets
killall xassets
# start watdog
watchdog -t 5 /dev/watchdog

# remove all data
rm -rf /home/xbrother/*
mkdir /home/xbrother/app
mkdir /home/xbrother/data

sync



INSTALL_FILE=`find $UDIR -name "ARM*.tgz"`

tar xf $INSTALL_FILE -C /home/xbrother/app

# start app
/home/xbrother/app/xassets --watchdog > /dev/null

sleep 2
sync
sleep 3
sync
echo 0 > /sys/class/gpio/gpio10/value


