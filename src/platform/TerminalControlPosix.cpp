#include "platform/TerminalControl.hpp"

#include <iostream>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace codearena::platform {

void setupConsole() {
    // POSIX terminals natively support UTF-8 and ANSI escape sequences.
}

TerminalSize getTerminalSize() {
    winsize ws{};
    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        return {static_cast<int>(ws.ws_col), static_cast<int>(ws.ws_row)};
    }
    return {80, 24};
}

std::string readPasswordMasked(const std::string& prompt) {
    std::cout << prompt << std::flush;

    if (!::isatty(STDIN_FILENO)) {
        std::string line;
        std::getline(std::cin, line);
        return line;
    }

    termios oldTerm{};
    if (::tcgetattr(STDIN_FILENO, &oldTerm) != 0) {
        std::string line;
        std::getline(std::cin, line);
        return line;
    }

    termios newTerm = oldTerm;
    newTerm.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
    newTerm.c_cc[VMIN] = 1;
    newTerm.c_cc[VTIME] = 0;
    ::tcsetattr(STDIN_FILENO, TCSANOW, &newTerm);

    std::string password;
    char ch = 0;
    while (::read(STDIN_FILENO, &ch, 1) == 1) {
        if (ch == '\n' || ch == '\r') {
            break;
        }
        if (ch == 127 || ch == '\b') {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b" << std::flush;
            }
        } else if (ch >= 32 && ch <= 126) {
            password.push_back(ch);
            std::cout << '*' << std::flush;
        }
    }

    ::tcsetattr(STDIN_FILENO, TCSANOW, &oldTerm);
    std::cout << '\n';
    return password;
}

struct RawModeGuard::Impl {
    termios savedTerm{};
};

RawModeGuard::RawModeGuard(bool enableBracketedPaste)
    : impl_(std::make_unique<Impl>()), bracketedPaste_(enableBracketedPaste) {
    if (!::isatty(STDIN_FILENO)) {
        return;
    }
    if (::tcgetattr(STDIN_FILENO, &impl_->savedTerm) != 0) {
        return;
    }
    termios raw = impl_->savedTerm;
    raw.c_iflag &= ~static_cast<tcflag_t>(ICRNL | IXON);
    raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1; // 100ms read timeout for responsive timers
    if (::tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0) {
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
        ::tcsetattr(STDIN_FILENO, TCSAFLUSH, &impl_->savedTerm);
    }
}

} // namespace codearena::platform
