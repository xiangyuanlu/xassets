

# 1)install
## 1.1 install toolchain
sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/


# 2)compile
## 2.1 ARM
mkdir -p build-arm  
cd build-arm  
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm  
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

