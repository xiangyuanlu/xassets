VERSION=$(git describe --tags HEAD | awk -F '-' '{print $1}')

PACKAGE=ARM-${VERSION}_XAS.tgz
MD5=ARM-${VERSION}_XAS.md5

DIST=dist

mkdir -p ${DIST}
mkdir -p build-arm
cd build-arm
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../
make
arm-linux-strip xassets

cd ../
cp -rf build-arm/xassets ${DIST}
cp -rf www ${DIST}

cd ${DIST}
tar -czvf ${PACKAGE} www xassets
md5sum ${PACKAGE} | awk '{print $$1}' > ${MD5}
