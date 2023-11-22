set(TARGET_NAME config)
add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC "include")

target_sources(${TARGET_NAME} PRIVATE 
"src/Config.cpp" 
"src/ConfigGlobal.cpp"
"src/ConfigPort.cpp"
"src/ConfigStrip.cpp"
"src/ConfigUser.cpp"
"src/ConfigGpio.cpp"
"src/ConfigWhiteList.cpp"
"src/ConfigNorth.cpp"
"src/ConfigZigbee.cpp"
"src/ConfigZigbeeNode.cpp"
"src/ConfigCcbIot.cpp"
"src/ConfigMetricId.cpp"
)
target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)

find_package(yaml-cpp REQUIRED)
find_package(OpenSSL REQUIRED)
# find_package(Xlnt REQUIRED)
target_link_libraries(${TARGET_NAME} PUBLIC resource_misc resource_yaml yaml-cpp util ssl spdlog)
