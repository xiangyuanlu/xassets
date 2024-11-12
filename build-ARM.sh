#!/usr/bin/env bash
VERSION=$(git describe --tags HEAD | awk -F '-' '{print $1}')

PACKAGE=ARM-${VERSION}_XAS.tgz
MD5=ARM-${VERSION}_XAS.md5

DIST=dist

rm -rf ${DIST}
mkdir -p ${DIST}

rm -rf build-arm
mkdir -p build-arm
cd build-arm
cmake -DCMAKE_BUILD_TYPE=Release -DRAINBOW_C=off -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../
make -j4

dump_syms ./xassets >xassets.sym
SYMBOS_PATH=$(head -n1 xassets.sym | awk -F ' ' '{print $4}')
mkdir -p ./symbols/xassets/${SYMBOS_PATH}
mv xassets.sym ./symbols/xassets/${SYMBOS_PATH}

arm-linux-strip xassets
#arm-linux-gnueabi-strip xassets
cd ../
cp -rf build-arm/xassets ${DIST}
cp -rf www ${DIST}
cp -rf autorun.sh ${DIST}
cp -rf S10install.sh ${DIST}
cp -rf ./Resource/misc/S68xassets ${DIST}
# cp -rf CCB-SDK/relylib ${DIST}
# cp -rf CCB-SDK/installrely.sh ${DIST}

cd ${DIST}
# tar -czvf ${PACKAGE} www xassets relylib installrely.sh
tar -czvf ${PACKAGE} www xassets
md5sum ${PACKAGE} >${MD5}
