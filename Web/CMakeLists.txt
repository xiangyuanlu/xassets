set(TARGET_NAME web)

add_library(${TARGET_NAME})

target_include_directories(
  ${TARGET_NAME}
  PUBLIC "include"
         "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/asio/include"
         "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include")

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PUBLIC ASIO_STANDALONE)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_link_libraries(
  ${TARGET_NAME}
  PUBLIC ${DROGON_LIBRARIES}
  config
  biz
  util
  north
         pthread
         uuid
         -lstdc++fs
         -latomic
         spdlog)
target_sources(${TARGET_NAME} PRIVATE 
"src/WebAPI.cpp"
"src/Debug/Debug.cpp"
"src/Debug/OrderTest.cpp"
"src/Debug/SerialTest.cpp"
"src/Debug/OrderTest.cpp"
"src/NetManager/NetManager.cpp"
"src/NetManager/Network.cpp"
"src/NetManager/WhiteList.cpp"
"src/StripManager/StripManager.cpp"
"src/Realtime/Realtime.cpp"
"src/Auth/Auth.cpp"
"src/System/System.cpp"
"src/Wireless/Zigbee.cpp"
"src/Tencent/Tencent.cpp"
)