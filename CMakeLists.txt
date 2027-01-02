cmake_minimum_required(VERSION 3.20)
project(CodeArena VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build options
option(BUILD_SERVER "Build codearena_server (requires mongocxx and OpenSSL)" ON)
option(BUILD_CLI    "Build student_cli and teacher_cli (zero DB dependencies)" ON)
option(BUILD_TESTS  "Build GoogleTest unit and integration test suite" ON)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# nlohmann_json (find installed package first; fallback to FetchContent)
# ---------------------------------------------------------------------------
find_package(nlohmann_json CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    message(STATUS "nlohmann_json not found locally — fetching v3.11.3 via FetchContent...")
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

# ---------------------------------------------------------------------------
# Target 1: codearena_common (Static Library — zero DB / OpenSSL deps)
# ---------------------------------------------------------------------------
set(COMMON_SOURCES
    src/common/EnvConfig.cpp
    src/common/Logger.cpp
    src/common/TimeUtils.cpp
    src/common/IdGenerator.cpp
    src/common/ProtocolCodec.cpp
    src/common/ConsoleUI.cpp
    src/common/models/User.cpp
    src/common/models/Problem.cpp
    src/common/models/Contest.cpp
    src/network/TCPClient.cpp
    src/network/TCPServer.cpp
)

if(WIN32)
    list(APPEND COMMON_SOURCES
        src/platform/SocketUtilsWin.cpp
        src/platform/TerminalControlWin.cpp
    )
else()
    list(APPEND COMMON_SOURCES
        src/platform/SocketUtilsPosix.cpp
        src/platform/TerminalControlPosix.cpp
    )
endif()

add_library(codearena_common STATIC ${COMMON_SOURCES})
target_include_directories(codearena_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(codearena_common PUBLIC
    nlohmann_json::nlohmann_json
    Threads::Threads
)
if(WIN32)
    target_link_libraries(codearena_common PUBLIC ws2_32)
endif()

# ---------------------------------------------------------------------------
# Target 2 & 3: student_cli & teacher_cli (Zero DB dependencies!)
# ---------------------------------------------------------------------------
if(BUILD_CLI)
    add_executable(student_cli
        src/student_cli/main.cpp
    )
    target_link_libraries(student_cli PRIVATE codearena_common)

    add_executable(teacher_cli
        src/teacher_cli/main.cpp
        src/teacher_cli/TeacherApp.cpp
        src/teacher_cli/AuthMenu.cpp
        src/teacher_cli/UserMgmtMenu.cpp
        src/teacher_cli/ProblemMenu.cpp
        src/teacher_cli/ContestMenu.cpp
    )
    target_link_libraries(teacher_cli PRIVATE codearena_common)
endif()

# ---------------------------------------------------------------------------
# Target 4: codearena_server (Links mongocxx, bsoncxx, OpenSSL::Crypto)
# ---------------------------------------------------------------------------
if(BUILD_SERVER)
    find_package(OpenSSL REQUIRED)

    find_package(mongocxx CONFIG QUIET)
    find_package(bsoncxx CONFIG QUIET)

    if(mongocxx_FOUND AND bsoncxx_FOUND)
        if(TARGET mongo::mongocxx_shared)
            set(CODEARENA_MONGOCXX_TARGETS mongo::mongocxx_shared mongo::bsoncxx_shared)
        elseif(TARGET mongo::mongocxx_static)
            set(CODEARENA_MONGOCXX_TARGETS mongo::mongocxx_static mongo::bsoncxx_static)
        else()
            message(FATAL_ERROR "Found mongocxx config, but neither mongo::mongocxx_shared nor mongo::mongocxx_static target exists.")
        endif()
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(MONGOCXX REQUIRED IMPORTED_TARGET libmongocxx)
        pkg_check_modules(BSONCXX REQUIRED IMPORTED_TARGET libbsoncxx)
        set(CODEARENA_MONGOCXX_TARGETS PkgConfig::MONGOCXX PkgConfig::BSONCXX)
    endif()

    add_executable(codearena_server
        src/server/main.cpp
        src/database/DatabaseManager.cpp
        src/database/UserRepository.cpp
        src/database/SessionRepository.cpp
        src/database/ActivityLogRepository.cpp
        src/database/ProblemRepository.cpp
        src/database/ContestRepository.cpp
        src/server/PasswordHasher.cpp
        src/server/AuthMiddleware.cpp
        src/server/SeedRunner.cpp
        src/server/RequestRouter.cpp
        src/server/services/AuthService.cpp
        src/server/services/UserService.cpp
        src/server/services/ProblemService.cpp
        src/server/services/ContestService.cpp
        src/server/handlers/AuthHandler.cpp
        src/server/handlers/UserHandler.cpp
        src/server/handlers/ProblemHandler.cpp
        src/server/handlers/ContestHandler.cpp
        src/server/ApplicationServer.cpp
    )
    target_link_libraries(codearena_server PRIVATE
        codearena_common
        OpenSSL::Crypto
        ${CODEARENA_MONGOCXX_TARGETS}
    )
endif()

# ---------------------------------------------------------------------------
# Target 5: GoogleTest Suites
# ---------------------------------------------------------------------------
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        find_package(GTest QUIET)
    endif()
    add_subdirectory(tests)

    add_executable(codearena_model_tests
        tests/unit/test_models.cpp
    )
    target_link_libraries(codearena_model_tests PRIVATE
        codearena_common
        GTest::gtest_main
    )
    include(GoogleTest)
    gtest_discover_tests(codearena_model_tests)

    if(BUILD_SERVER)
        add_executable(codearena_crypto_tests
            tests/unit/test_crypto.cpp
            src/server/PasswordHasher.cpp
        )
        target_link_libraries(codearena_crypto_tests PRIVATE
            codearena_common
            OpenSSL::Crypto
            GTest::gtest_main
        )
        include(GoogleTest)
        gtest_discover_tests(codearena_crypto_tests)
    endif()
endif()
