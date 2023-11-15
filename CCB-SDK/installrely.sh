#!/bin/sh
cp -rf ./relylib/*.so /usr/lib/
if [! -f /usr/lib/libcurl.so.4 ]; then
    ln -s /usr/lib/libcurl.so /usr/lib/libcurl.so.4
fi

cp -rf ./relylib/ntp* /usr/bin/
