#!/bin/sh


UDIR=/media/BOOT


echo 0 > /sys/class/gpio/gpio10/value

# kill xassets
killall xassets
# start watdog
watchdog -t 5 /dev/watchdog

# remove all data
rm -rf /home/xbrother/*
mkdir /home/xbrother/app
mkdir /home/xbrother/data

sync


cp S68

INSTALL_FILE=`find $UDIR -name "ARM*.tgz"`

tar xf $INSTALL_FILE -C /home/xbrother/app


cp -rf $UDIR/S68xassets /etc/init.d/
chmod a+x /etc/init.d/S68xassets
# start app
# /home/xbrother/app/xassets --watchdog > /dev/null &

sync
echo 1 > /sys/class/gpio/gpio10/value


