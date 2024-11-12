set(TARGET_NAME north)

add_library(${TARGET_NAME})




find_package(PkgConfig REQUIRED)

# pkg_search_module(PKG_MOSQUITTO REQUIRED  "libmosquittopp")
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/cmake)
include(mosquittopp)

target_include_directories(
  ${TARGET_NAME}
  PUBLIC 
  "include"
  "../"
  "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/../CCB-SDK/include"
  # ${PKG_MOSQUITTO_INCLUDE_DIRS}
  # "${CMAKE_CURRENT_SOURCE_DIR}/../mosquitto/lib/cpp"
  )

find_package(Protobuf REQUIRED)

add_definitions(-D MQTT_BREAKCACHE)

target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PUBLIC ASIO_STANDALONE)
target_link_libraries(
  ${TARGET_NAME}
  PUBLIC 
  ${DROGON_LIBRARIES}
  config
  util
  biz
  spdlog
  # iotsafe
  # ${PKG_MOSQUITTO_LIBRARIES}
  mosquittopp_static
  libmosquitto_static
  # iotmqttsdk
  ${Protobuf_LIBRARIES}
         pthread
         uuid
         -lstdc++fs
         -latomic)
target_sources(${TARGET_NAME} PRIVATE 
# "src/CCB/CCBIOT.cpp"
"src/XBRO/KEMQTT.cpp"
"src/NorthManager.cpp"
"src/Protobuf/XLink.pb.cc"
)