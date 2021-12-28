#!/bin/sh


UDIR=/xbrother/upgrade


echo 0 > /sys/class/gpio/gpio10/value

# kill xassets
killall xassets

# remove all data
rm -rf /home/xbrother/app/xassets
mkdir /home/xbrother/app/xassets

sync


INSTALL_FILE=`find $UDIR -name "ARM*.tgz"`

tar xf $INSTALL_FILE -C /home/xbrother/app/xassets


cp -rf /xbrother/app/xassets/S68xassets /etc/init.d/
chmod a+x /etc/init.d/S68xassets

cp -rf /xbrother/app/xassets/xas.sh /usr/bin/
chmod a+x /usr/bin/xas.sh
# start app
/home/xbrother/app/xassets/xassets > /dev/null &

sync
echo 1 > /sys/class/gpio/gpio10/value


