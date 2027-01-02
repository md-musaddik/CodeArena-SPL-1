#include "server/PasswordHasher.hpp"

#include <cstdint>
#include <iomanip>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace codearena::server {

namespace {

std::string bytesToHex(const std::uint8_t* data, std::size_t len) {
    static constexpr char kHexDigits[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (std::size_t i = 0; i < len; ++i) {
        out.push_back(kHexDigits[(data[i] >> 4) & 0x0FU]);
        out.push_back(kHexDigits[data[i] & 0x0FU]);
    }
    return out;
}

int hexNibble(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return 10 + (ch - 'a');
    }
    if (ch >= 'A' && ch <= 'F') {
        return 10 + (ch - 'A');
    }
    return -1;
}

bool hexToBytes(const std::string& hex, std::vector<std::uint8_t>& out) {
    if (hex.empty() || (hex.size() % 2) != 0) {
        return false;
    }
    out.clear();
    out.reserve(hex.size() / 2);
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        const int hi = hexNibble(hex[i]);
        const int lo = hexNibble(hex[i + 1]);
        if (hi < 0 || lo < 0) {
            out.clear();
            return false;
        }
        out.push_back(static_cast<std::uint8_t>((hi << 4) | lo));
    }
    return true;
}

std::string randomHexBytes(std::size_t numBytes) {
    if (numBytes == 0) {
        throw std::invalid_argument("Random byte length must be > 0");
    }
    std::vector<std::uint8_t> buf(numBytes);
    if (RAND_bytes(buf.data(), static_cast<int>(buf.size())) != 1) {
        throw std::runtime_error("OpenSSL RAND_bytes failed");
    }
    return bytesToHex(buf.data(), buf.size());
}

} // namespace

std::string PasswordHasher::generateSaltHex(std::size_t numBytes) {
    return randomHexBytes(numBytes);
}

std::string PasswordHasher::generateSessionToken(std::size_t numBytes) {
    return randomHexBytes(numBytes);
}

std::string PasswordHasher::hashPasswordPbkdf2(
    const std::string& password,
    const std::string& saltHex,
    int iterations) {
    if (iterations <= 0) {
        throw std::invalid_argument("PBKDF2 iteration count must be positive");
    }
    std::vector<std::uint8_t> saltBytes;
    if (!hexToBytes(saltHex, saltBytes)) {
        throw std::invalid_argument("Invalid hex-encoded salt");
    }

    std::uint8_t derivedKey[kHashBytes] = {};
    const int rc = PKCS5_PBKDF2_HMAC(
        password.data(),
        static_cast<int>(password.size()),
        saltBytes.data(),
        static_cast<int>(saltBytes.size()),
        iterations,
        EVP_sha256(),
        static_cast<int>(kHashBytes),
        derivedKey);

    if (rc != 1) {
        OPENSSL_cleanse(derivedKey, sizeof(derivedKey));
        throw std::runtime_error("OpenSSL PKCS5_PBKDF2_HMAC failed");
    }

    std::string hexHash = bytesToHex(derivedKey, sizeof(derivedKey));
    OPENSSL_cleanse(derivedKey, sizeof(derivedKey));
    return hexHash;
}

bool PasswordHasher::verifyPassword(
    const std::string& password,
    const std::string& saltHex,
    const std::string& expectedHashHex,
    int iterations) {
    if (saltHex.empty() || expectedHashHex.empty() || iterations <= 0) {
        return false;
    }
    try {
        const std::string computed = hashPasswordPbkdf2(password, saltHex, iterations);
        return constantTimeEquals(computed, expectedHashHex);
    } catch (...) {
        return false;
    }
}

bool PasswordHasher::constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    if (a.empty()) {
        return true;
    }
    return CRYPTO_memcmp(a.data(), b.data(), a.size()) == 0;
}

} // namespace codearena::server
