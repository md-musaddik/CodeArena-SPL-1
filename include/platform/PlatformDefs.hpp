#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_WIN32)
    #define CODEARENA_PLATFORM_WINDOWS 1
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
#elif defined(__APPLE__)
    #define CODEARENA_PLATFORM_MACOS 1
    #define CODEARENA_PLATFORM_POSIX 1
#elif defined(__linux__)
    #define CODEARENA_PLATFORM_LINUX 1
    #define CODEARENA_PLATFORM_POSIX 1
#else
    #define CODEARENA_PLATFORM_POSIX 1
#endif

namespace codearena::platform {

// Portable opaque socket handle: maps losslessly to int on POSIX and SOCKET on Windows
// without leaking <winsock2.h> or <sys/socket.h> into common headers.
using SocketHandle = std::intptr_t;
constexpr SocketHandle kInvalidSocket = static_cast<SocketHandle>(-1);

} // namespace codearena::platform
