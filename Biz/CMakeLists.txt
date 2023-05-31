set(TARGET_NAME biz)

add_library(${TARGET_NAME})

set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/../cmake;${CMAKE_MODULE_PATH}")

target_include_directories(${TARGET_NAME} PUBLIC 
"include"
"${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include"
)

include(abseil)

target_compile_features(${TARGET_NAME} PRIVATE cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_link_libraries(${TARGET_NAME} PUBLIC config util spdlog pthread absl::synchronization )
target_sources(
  ${TARGET_NAME}
  PRIVATE 
  "src/AssetsManager.cpp"
  "src/AssetStrip.cpp"
  "src/ETag.cpp"
  "src/FirmwareManager.cpp"
  "src/StripTest.cpp"
  "src/XDUDManager.cpp"
  "src/Monitor/Telemetry.cpp"
  "src/Monitor/Metric.cpp"
  "src/Monitor/MetricQueue.cpp"
  "src/Monitor/MetricManager.cpp"
  "src/Transfer/Channel.cpp"
  "src/Transfer/PairChannel.cpp"
  "src/Transfer/ZigbeeChannel.cpp"
  "src/Transfer/Request.cpp"
  "src/Transfer/Response.cpp"     
  "src/Transfer/Transaction.cpp" 
  "src/Transfer/PortManager.cpp" 
  "src/ETagLedManager.cpp"
  "src/ZigbeeManager.cpp"
  "src/ZigbeeNode.cpp"
  )
