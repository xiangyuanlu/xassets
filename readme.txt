1) install toolchain

sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/


2) compile
cd build
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ..
