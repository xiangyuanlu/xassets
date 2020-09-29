1) install toolchain

sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/


2) compile
cd build
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ..


3) lib 

3.1 gflags
mkdir build && cd build && cmake ../ && make && make install


3.2 spdlog
mkdir build && cd build && cmake ../ && make && make install
