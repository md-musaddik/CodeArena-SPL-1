#include "platform/PlatformDefs.hpp"
#include "platform/TerminalControl.hpp"

#include <conio.h>
#include <iostream>
#include <windows.h>

namespace codearena::platform {

void setupConsole() {
    ::SetConsoleOutputCP(CP_UTF8);
    ::SetConsoleCP(CP_UTF8);

    HANDLE hOut = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD outMode = 0;
        if (::GetConsoleMode(hOut, &outMode)) {
            outMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            ::SetConsoleMode(hOut, outMode);
        }
    }
}

TerminalSize getTerminalSize() {
    HANDLE hOut = ::GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (hOut != INVALID_HANDLE_VALUE && ::GetConsoleScreenBufferInfo(hOut, &csbi)) {
        const int cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        const int rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
        if (cols > 0 && rows > 0) {
            return {cols, rows};
        }
    }
    return {80, 24};
}

std::string readPasswordMasked(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string password;

    while (true) {
        const int ch = ::_getch();
        if (ch == '\r' || ch == '\n') {
            break;
        }
        if (ch == 0 || ch == 224) {
            // Skip extended key second byte (arrows, function keys)
            (void)::_getch();
            continue;
        }
        if (ch == '\b' || ch == 127) {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b" << std::flush;
            }
        } else if (ch >= 32 && ch <= 126) {
            password.push_back(static_cast<char>(ch));
            std::cout << '*' << std::flush;
        }
    }

    std::cout << '\n';
    return password;
}

struct RawModeGuard::Impl {
    HANDLE hIn = INVALID_HANDLE_VALUE;
    DWORD savedInMode = 0;
};

RawModeGuard::RawModeGuard(bool enableBracketedPaste)
    : impl_(std::make_unique<Impl>()), bracketedPaste_(enableBracketedPaste) {
    setupConsole();
    impl_->hIn = ::GetStdHandle(STD_INPUT_HANDLE);
    if (impl_->hIn == INVALID_HANDLE_VALUE) {
        return;
    }
    if (!::GetConsoleMode(impl_->hIn, &impl_->savedInMode)) {
        return;
    }
    DWORD rawMode = impl_->savedInMode;
    rawMode &= ~static_cast<DWORD>(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT);
    rawMode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
    if (::SetConsoleMode(impl_->hIn, rawMode)) {
        active_ = true;
        if (bracketedPaste_) {
            std::cout << "\x1b[?2004h" << std::flush;
        }
    }
}

RawModeGuard::~RawModeGuard() {
    if (active_) {
        if (bracketedPaste_) {
            std::cout << "\x1b[?2004l" << std::flush;
        }
        ::SetConsoleMode(impl_->hIn, impl_->savedInMode);
    }
}

} // namespace codearena::platform
