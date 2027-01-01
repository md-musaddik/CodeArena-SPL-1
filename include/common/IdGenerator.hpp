#pragma once

#include <string>

namespace codearena {

class IdGenerator {
public:
    // Generates collision-resistant readable IDs, e.g. generate("USR") -> "USR-9F2A1C0B".
    static std::string generate(const std::string& prefix);
    static std::string nextRequestId();
};

} // namespace codearena
