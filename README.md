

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


生成可读调用栈的前提条件是由符号文件。 符号文件可以通过以下方法生产：

在编译应用的二进制代码时使用 -g 选项
用 ./configure && make 编译 dump_syms
用 dump_sys 生成符号文件，如 $ dump_syms ./xassets > xassets.sym
在使用 minidump_stackwalk 前，要将符号文件放到文件第一行指定的目录中。 可以参考 Mozilla 仓库里的 symbolstore.py 或下面的示例。

$ head -n1 xassets.sym
MODULE Linux arm 40987F604A51DD800760F2EE341102CC0 xassets
$ mkdir -p ./symbols/xassets/6EDC6ACDB282125843FD59DA9C81BD830
$ mv xassets.sym ./symbols/xassets/6EDC6ACDB282125843FD59DA9C81BD830

minidump_stackwalk ./366918c8-7b83-4e1c-76674baa-3f70cbfa.dmp ./symbols/


## 3.6 CCB SDK


cd CCB-SDK
sh ./install.sh


此分支从V2.3.14中拉取，为兼容彩虹C的GU软件，作为单模块合并到GU中。
单模块编译：
cd /KE_BUILD
make build -e  PACKAGES_MODEL=release TAG_VERSION=2.3.14.2