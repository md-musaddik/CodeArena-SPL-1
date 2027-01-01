#include "server/PasswordHasher.hpp"

#include <algorithm>
#include <cctype>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>

using codearena::server::PasswordHasher;

namespace {
bool isLowerHex(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}
} // namespace

TEST(PasswordHasherTest, GeneratesUnique16ByteHexSalts) {
    const std::string saltA = PasswordHasher::generateSaltHex();
    const std::string saltB = PasswordHasher::generateSaltHex();

    EXPECT_EQ(saltA.size(), 32U);
    EXPECT_EQ(saltB.size(), 32U);
    EXPECT_TRUE(isLowerHex(saltA));
    EXPECT_TRUE(isLowerHex(saltB));
    EXPECT_NE(saltA, saltB);
}

TEST(PasswordHasherTest, GeneratesUnique32ByteHexSessionTokens) {
    const std::string tokA = PasswordHasher::generateSessionToken();
    const std::string tokB = PasswordHasher::generateSessionToken();

    EXPECT_EQ(tokA.size(), 64U);
    EXPECT_EQ(tokB.size(), 64U);
    EXPECT_TRUE(isLowerHex(tokA));
    EXPECT_TRUE(isLowerHex(tokB));
    EXPECT_NE(tokA, tokB);
}

TEST(PasswordHasherTest, MatchesKnownPbkdf2HmacSha256Vector) {
    // Standard PBKDF2-HMAC-SHA256 vector: password="password", salt="salt" (hex 73616c74), iter=1, dkLen=32
    const std::string derived = PasswordHasher::hashPasswordPbkdf2("password", "73616c74", 1);
    EXPECT_EQ(derived, "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
}

TEST(PasswordHasherTest, HashAndVerifyRoundTripWith100kIterations) {
    const std::string salt = PasswordHasher::generateSaltHex();
    const std::string hash = PasswordHasher::hashPasswordPbkdf2("CodeArena#2026!", salt);

    EXPECT_EQ(hash.size(), 64U);
    EXPECT_TRUE(isLowerHex(hash));
    EXPECT_TRUE(PasswordHasher::verifyPassword("CodeArena#2026!", salt, hash));
    EXPECT_FALSE(PasswordHasher::verifyPassword("WrongPassword123", salt, hash));

    // Tamper 1 hex character in the stored hash
    std::string tamperedHash = hash;
    tamperedHash[0] = (tamperedHash[0] == 'a') ? 'b' : 'a';
    EXPECT_FALSE(PasswordHasher::verifyPassword("CodeArena#2026!", salt, tamperedHash));

    // Different salt fails verification
    const std::string otherSalt = PasswordHasher::generateSaltHex();
    EXPECT_FALSE(PasswordHasher::verifyPassword("CodeArena#2026!", otherSalt, hash));
}

TEST(PasswordHasherTest, IdenticalPasswordsWithDifferentSaltsProduceDifferentHashes) {
    const std::string salt1 = PasswordHasher::generateSaltHex();
    const std::string salt2 = PasswordHasher::generateSaltHex();

    const std::string hash1 = PasswordHasher::hashPasswordPbkdf2("SamePassword123", salt1, 1000);
    const std::string hash2 = PasswordHasher::hashPasswordPbkdf2("SamePassword123", salt2, 1000);
    EXPECT_NE(hash1, hash2);
}

TEST(PasswordHasherTest, ConstantTimeEqualsEdgeCases) {
    EXPECT_TRUE(PasswordHasher::constantTimeEquals("", ""));
    EXPECT_TRUE(PasswordHasher::constantTimeEquals("SPL1-TEAM18-SECRET", "SPL1-TEAM18-SECRET"));
    EXPECT_FALSE(PasswordHasher::constantTimeEquals("SPL1-TEAM18-SECRET", "SPL1-TEAM18-SECREX"));
    EXPECT_FALSE(PasswordHasher::constantTimeEquals("short", "longer-string"));
    EXPECT_FALSE(PasswordHasher::constantTimeEquals("", "non-empty"));
}

TEST(PasswordHasherTest, RejectsInvalidSaltHexGracefully) {
    EXPECT_THROW(
        (void)PasswordHasher::hashPasswordPbkdf2("ValidPass123", "not-hex!"),
        std::invalid_argument);
    EXPECT_FALSE(PasswordHasher::verifyPassword("ValidPass123", "not-hex!", "abcd"));
}
