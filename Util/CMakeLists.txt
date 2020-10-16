cmake_minimum_required(VERSION 3.14)
set(TARGET_NAME util)
add_library(${TARGET_NAME})


target_include_directories(${TARGET_NAME} PUBLIC "include")
target_sources(${TARGET_NAME} PRIVATE 
"src/SerialPort.cpp"
"src/CRC16.cpp"
"src/Gpio.cpp"
"src/Exec.cpp"
"src/Time.cpp"
"src/UtilString.cpp"
)


target_link_libraries(${TARGET_NAME} PRIVATE uuid)
