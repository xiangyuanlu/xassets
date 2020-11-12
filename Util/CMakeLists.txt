cmake_minimum_required(VERSION 3.14)
set(TARGET_NAME util)
add_library(${TARGET_NAME})

find_package(OpenSSL REQUIRED)
target_include_directories(${TARGET_NAME} PUBLIC "include"  "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include")
target_sources(${TARGET_NAME} PRIVATE 
"src/SerialPort.cpp"
"src/SerialPortEvent.cpp"
"src/CRC16.cpp"
"src/Gpio.cpp"
"src/Exec.cpp"
"src/Time.cpp"
"src/HwAgent.cpp"
"src/UtilString.cpp"
"src/Network.cpp"
"src/Base64.cpp"
)


target_link_libraries(${TARGET_NAME} PRIVATE uuid resource_misc ${OPENSSL_LIBRARIES})
