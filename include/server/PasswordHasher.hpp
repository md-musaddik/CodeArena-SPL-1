#pragma once

#include <cstddef>
#include <string>

namespace codearena::server {

class PasswordHasher {
public:
    static constexpr std::size_t kSaltBytes = 16;
    static constexpr std::size_t kHashBytes = 32;
    static constexpr std::size_t kTokenBytes = 32;
    static constexpr int kPbkdf2Iterations = 100000;

    // Generates cryptographically secure random bytes encoded as lowercase hex.
    static std::string generateSaltHex(std::size_t numBytes = kSaltBytes);
    static std::string generateSessionToken(std::size_t numBytes = kTokenBytes);

    // Derives a 32-byte PBKDF2-HMAC-SHA256 hash encoded as 64 lowercase hex characters.
    static std::string hashPasswordPbkdf2(
        const std::string& password,
        const std::string& saltHex,
        int iterations = kPbkdf2Iterations);

    // Constant-time verification of plaintext password against stored hex salt & hash.
    static bool verifyPassword(
        const std::string& password,
        const std::string& saltHex,
        const std::string& expectedHashHex,
        int iterations = kPbkdf2Iterations);

    // Constant-time equality comparison backed by OpenSSL CRYPTO_memcmp.
    static bool constantTimeEquals(const std::string& a, const std::string& b);
};

} // namespace codearena::server
