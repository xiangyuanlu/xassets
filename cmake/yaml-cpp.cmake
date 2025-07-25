include(FetchContent)

FetchContent_Declare(
    yaml-cpp 
    # SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../third_party/openssl-1.1.1k
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../ThirdParty/yaml-cpp-master
)

FetchContent_MakeAvailable(yaml-cpp)