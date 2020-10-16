

# 1)install
## 1.1 install toolchain
sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/

## 1.2 serial over tcp

on board  
socat TCP-LISTEN:2002 /dev/ttyS1,b9600,raw,echo=0  
on computer  
socat PTY,link=/dev/ttyV2,raw,crnl TCP:192.168.2.75:2002  

# 2)compile
## 2.1 ARM
mkdir -p build-arm  
cd build-arm  
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../   
make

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


