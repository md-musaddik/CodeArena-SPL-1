#include "common/IdGenerator.hpp"

#include <atomic>
#include <iomanip>
#include <mutex>
#include <random>
#include <sstream>

namespace codearena {

namespace {
std::atomic<std::uint64_t> gRequestCounter{1};
std::mutex gRngMutex;
std::mt19937_64& rng() {
    static std::mt19937_64 engine{std::random_device{}()};
    return engine;
}
} // namespace

std::string IdGenerator::generate(const std::string& prefix) {
    std::uint64_t value = 0;
    {
        std::lock_guard<std::mutex> lock(gRngMutex);
        value = rng()();
    }
    std::ostringstream oss;
    oss << prefix << '-' << std::uppercase << std::hex << std::setw(8) << std::setfill('0')
        << (value & 0xFFFFFFFFULL);
    return oss.str();
}

std::string IdGenerator::nextRequestId() {
    return "req-" + std::to_string(gRequestCounter.fetch_add(1));
}

} // namespace codearena
