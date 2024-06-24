include(FetchContent)

FetchContent_Declare(
    abseil 
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../ThirdParty/abseil-cpp
)

FetchContent_MakeAvailable(abseil)