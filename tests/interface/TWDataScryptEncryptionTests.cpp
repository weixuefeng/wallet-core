// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "TestUtilities.h"

#include <TrustWalletCore/TWDataScryptEncryption.h>

using nlohmann::json;

namespace {

// Scrypt and AES-CTR computed with Node.js crypto and the MAC with Trezor Keccak-256.
const json versionOneFixture = {
    {"version", 1},
    {"crypto", {
        {"cipher", "aes-128-ctr"},
        {"cipherparams", {{"iv", "000102030405060708090a0b0c0d0e0f"}}},
        {"ciphertext", "c121ec1629"},
        {"kdf", "scrypt"},
        {"kdfparams", {
            {"n", 262144}, {"r", 8}, {"p", 1}, {"dklen", 32},
            {"salt", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"},
        }},
        {"mac", "e4b8721c431f3c8fa9d80198f20f40662cd79c2426a8bc871abc68af74cb529a"},
    }},
};

auto dataFromJsonText(const std::string& text) {
    return WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
}

} // namespace

TEST(TWDataScryptEncryption, BinaryRoundTrip) {
    const auto plaintext = DATA("00ff010080");
    const auto password = DATA("7061737300ff776f7264");
    const auto encrypted = WRAPD(TWDataScryptEncryptionEncrypt(plaintext.get(), password.get()));
    ASSERT_NE(encrypted, nullptr);

    const auto envelope = json::parse(*dataFromTWData(encrypted.get()));
    EXPECT_EQ(envelope.at("version"), 1);
    const auto& crypto = envelope.at("crypto");
    EXPECT_EQ(crypto.at("cipher"), "aes-128-ctr");
    EXPECT_EQ(crypto.at("kdf"), "scrypt");
    const auto& params = crypto.at("kdfparams");
    EXPECT_EQ(params.at("n"), 262144);
    EXPECT_EQ(params.at("r"), 8);
    EXPECT_EQ(params.at("p"), 1);
    EXPECT_EQ(params.at("dklen"), 32);
    EXPECT_EQ(params.at("salt").get<std::string>().size(), 64);
    EXPECT_EQ(crypto.at("cipherparams").at("iv").get<std::string>().size(), 32);
    EXPECT_EQ(crypto.at("mac").get<std::string>().size(), 64);

    const auto decrypted = WRAPD(TWDataScryptEncryptionDecrypt(encrypted.get(), password.get()));
    ASSERT_NE(decrypted, nullptr);
    EXPECT_TRUE(TWDataEqual(decrypted.get(), plaintext.get()));

    const auto wrongPassword = DATA("70617373");
    EXPECT_EQ(WRAPD(TWDataScryptEncryptionDecrypt(encrypted.get(), wrongPassword.get())), nullptr);

    const auto second = WRAPD(TWDataScryptEncryptionEncrypt(plaintext.get(), password.get()));
    ASSERT_NE(second, nullptr);
    const auto secondCrypto = json::parse(*dataFromTWData(second.get())).at("crypto");
    EXPECT_NE(secondCrypto.at("kdfparams").at("salt"), params.at("salt"));
    EXPECT_NE(secondCrypto.at("cipherparams").at("iv"), crypto.at("cipherparams").at("iv"));
}

TEST(TWDataScryptEncryption, EmptyPlaintextAndPassword) {
    const auto empty = WRAPD(TWDataCreateWithSize(0));
    const auto encrypted = WRAPD(TWDataScryptEncryptionEncrypt(empty.get(), empty.get()));
    ASSERT_NE(encrypted, nullptr);
    const auto envelope = json::parse(*dataFromTWData(encrypted.get()));
    EXPECT_EQ(envelope.at("crypto").at("ciphertext"), "");

    const auto decrypted = WRAPD(TWDataScryptEncryptionDecrypt(encrypted.get(), empty.get()));
    ASSERT_NE(decrypted, nullptr);
    EXPECT_EQ(TWDataSize(decrypted.get()), 0u);
}

TEST(TWDataScryptEncryption, InvalidEnvelope) {
    const auto password = DATA("00ff");
    const auto expectRejected = [&](const std::string& serialized) {
        const auto input = dataFromJsonText(serialized);
        EXPECT_EQ(WRAPD(TWDataScryptEncryptionDecrypt(input.get(), password.get())), nullptr);
    };

    const std::pair<const char*, json> invalidFields[] = {
        {"/version", 2},
        {"/version", 1.0},
        {"/crypto", nullptr},
        {"/crypto/cipher", "aes-256-ctr"},
        {"/crypto/kdf", "pbkdf2"},
        {"/crypto/kdfparams/n", 16384},
        {"/crypto/kdfparams/n", 4295229440ULL},
        {"/crypto/kdfparams/r", 8.0},
        {"/crypto/kdfparams/p", "1"},
        {"/crypto/kdfparams/dklen", 16},
        {"/crypto/kdfparams/salt", "00"},
        {"/crypto/cipherparams/iv", std::string(32, 'g')},
        {"/crypto/mac", std::string(63, '0')},
        {"/crypto/ciphertext", "f"},
        {"/crypto/ciphertext", "0xff"},
        {"/crypto/ciphertext", std::string("0\0", 2)},
    };
    for (const auto& [path, value] : invalidFields) {
        SCOPED_TRACE(path);
        auto invalid = versionOneFixture;
        invalid[json::json_pointer(path)] = value;
        expectRejected(invalid.dump());
    }
    expectRejected("{");
    expectRejected("{}");
    expectRejected(versionOneFixture.dump() + '\0' + "trailing bytes");
}

TEST(TWDataScryptEncryption, DecryptsVersionOneFixtureAndRejectsModifiedCiphertext) {
    const auto password = DATA("00ff");
    const auto expected = DATA("00ff010080");
    const auto input = dataFromJsonText(versionOneFixture.dump());
    const auto plaintext = WRAPD(TWDataScryptEncryptionDecrypt(input.get(), password.get()));
    ASSERT_NE(plaintext, nullptr);
    EXPECT_TRUE(TWDataEqual(plaintext.get(), expected.get()));

    auto modified = versionOneFixture;
    modified["crypto"]["ciphertext"] = "c021ec1629";
    const auto modifiedInput = dataFromJsonText(modified.dump());
    EXPECT_EQ(WRAPD(TWDataScryptEncryptionDecrypt(modifiedInput.get(), password.get())), nullptr);
}
