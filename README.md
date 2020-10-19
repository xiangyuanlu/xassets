

# 1)install
## 1.1 install toolchain
sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/

## 1.2 serial over tcp

on board  
socat TCP-LISTEN:2001 /dev/ttyS1,b9600,raw,echo=0 & 
socat TCP-LISTEN:2002 /dev/ttyS2,b9600,raw,echo=0 &
socat TCP-LISTEN:2003 /dev/ttyS3,b9600,raw,echo=0 & 
socat TCP-LISTEN:2004 /dev/ttyS4,b9600,raw,echo=0 & 
socat TCP-LISTEN:2005 /dev/ttyS5,b9600,raw,echo=0 & 
socat TCP-LISTEN:2006 /dev/ttyS6,b9600,raw,echo=0 & 
socat TCP-LISTEN:2007 /dev/ttyS7,b9600,raw,echo=0 & 
socat TCP-LISTEN:2008 /dev/ttyS8,b9600,raw,echo=0 &

on computer  
socat PTY,link=/dev/ttyV1,raw,crnl TCP:192.168.2.75:2001 &
socat PTY,link=/dev/ttyV2,raw,crnl TCP:192.168.2.75:2002 &
socat PTY,link=/dev/ttyV3,raw,crnl TCP:192.168.2.75:2003 &
socat PTY,link=/dev/ttyV4,raw,crnl TCP:192.168.2.75:2004 &
socat PTY,link=/dev/ttyV5,raw,crnl TCP:192.168.2.75:2005 &
socat PTY,link=/dev/ttyV6,raw,crnl TCP:192.168.2.75:2006 &
socat PTY,link=/dev/ttyV7,raw,crnl TCP:192.168.2.75:2007 &
socat PTY,link=/dev/ttyV8,raw,crnl TCP:192.168.2.75:2008 &
# 2)compile
## 2.1 ARM
mkdir -p build-arm  
cd build-arm  
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../   
make


cmake -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  
cmake -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  

## 2.2 X86
mkdir -p build  
cd build 
cmake ../  
make

# 3) Libs

## 3.1 gflags
mkdir build && cd build && cmake ../ && make && make install
## 3.2 spdlog
mkdir build && cd build && cmake ../ && make && make install
## 3.3 yaml-cpp 
mkdir build && cd build && cmake ../ && make && make install

## 3.4 mosquitto
mkdir build && cd build && cmake -DDOCUMENTATION=OFF ../ && make && make install  


usage in cmake :

find_package(PkgConfig REQUIRED)
pkg_search_module(PKG_MOSQUITTO REQUIRED  libmosquitto)


target_include_directories(
  ${TARGET_NAME}
  PUBLIC "include"
  ${PKG_MOSQUITTO_INCLUDE_DIRS}
  )


## 3.5 google breakpad

arm cross-compile
./configure --host=arm-linux --prefix=/usr/
make  
make DESTDIR=/usr/local/sdk-xbm/arm-xbrother-linux-gnueabi/sysroot/ install    


