#pragma once

#include <memory>
#include <string>

namespace codearena::platform {

struct TerminalSize {
    int cols = 80;
    int rows = 24;
};

// Initializes UTF-8 and ANSI Virtual Terminal mode (essential on Windows 10/11).
void setupConsole();

// Queries current terminal dimensions (falls back to 80x24 if non-interactive).
TerminalSize getTerminalSize();

// Prompts and reads a password without echoing plaintext characters (prints '*' per char).
std::string readPasswordMasked(const std::string& prompt);

// RAII raw-terminal guard: enables raw character input (and optional bracketed paste mode)
// and guarantees restoration of original terminal flags on scope exit.
class RawModeGuard {
public:
    explicit RawModeGuard(bool enableBracketedPaste = false);
    ~RawModeGuard();

    RawModeGuard(const RawModeGuard&) = delete;
    RawModeGuard& operator=(const RawModeGuard&) = delete;

    bool isActive() const noexcept { return active_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool active_ = false;
    bool bracketedPaste_ = false;
};

} // namespace codearena::platform
