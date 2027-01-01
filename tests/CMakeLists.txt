find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
    find_package(GTest QUIET)
endif()

if(NOT GTest_FOUND)
    include(FetchContent)
    message(STATUS "GoogleTest not found locally — fetching v1.14.0 via FetchContent...")
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(codearena_tests
    unit/test_protocol_codec.cpp
    integration/test_tcp_loopback.cpp
)

target_link_libraries(codearena_tests PRIVATE
    codearena_common
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(codearena_tests)
