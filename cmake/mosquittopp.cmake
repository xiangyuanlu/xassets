include(FetchContent)

FetchContent_Declare(
    mosquittopp 
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../ThirdParty/mosquitto
)

FetchContent_MakeAvailable(mosquittopp)