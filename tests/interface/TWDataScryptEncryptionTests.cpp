// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2026 Trust Wallet.

#include "TestUtilities.h"
#include <TrustWalletCore/TWDataScryptEncryption.h>

TEST(TWDataScryptEncryption, BinaryRoundTripAndRandomness) {
    auto data = DATA("00ff80e4b8ade696870001");
    auto password = DATA("7061737300776f7264");
    auto first = WRAPD(TWDataScryptEncryptionEncrypt(data.get(), password.get()));
    auto second = WRAPD(TWDataScryptEncryptionEncrypt(data.get(), password.get()));
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    const auto json = nlohmann::json::parse(dataFromTWData(first.get())->begin(), dataFromTWData(first.get())->end());
    const auto other = nlohmann::json::parse(dataFromTWData(second.get())->begin(), dataFromTWData(second.get())->end());
    EXPECT_EQ(json["version"], 1);
    EXPECT_EQ(json["crypto"]["kdf"], "scrypt");
    EXPECT_EQ(json["crypto"]["cipher"], "aes-128-ctr");
    EXPECT_NE(json["crypto"]["cipherparams"]["iv"], other["crypto"]["cipherparams"]["iv"]);
    EXPECT_NE(json["crypto"]["kdfparams"]["salt"], other["crypto"]["kdfparams"]["salt"]);
    auto decrypted = WRAPD(TWDataScryptEncryptionDecrypt(first.get(), password.get()));
    ASSERT_NE(decrypted, nullptr);
    EXPECT_EQ(*dataFromTWData(decrypted.get()), *dataFromTWData(data.get()));

    auto wrongPassword = DATA("01");
    EXPECT_EQ(TWDataScryptEncryptionDecrypt(first.get(), wrongPassword.get()), nullptr);

    auto tampered = json;
    auto ciphertext = tampered["crypto"]["ciphertext"].get<std::string>();
    ciphertext[0] = ciphertext[0] == '0' ? '1' : '0';
    tampered["crypto"]["ciphertext"] = ciphertext;
    auto encoded = tampered.dump();
    auto corrupted = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(encoded.data()), encoded.size()));
    EXPECT_EQ(TWDataScryptEncryptionDecrypt(corrupted.get(), password.get()), nullptr);

    // These cases must fail before running Scrypt, including zero r/p and excessive costs.
    const auto rejects = [&](const nlohmann::json& invalid) {
        const auto text = invalid.dump();
        auto bytes = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
        EXPECT_EQ(TWDataScryptEncryptionDecrypt(bytes.get(), password.get()), nullptr);
    };
    for (const auto& field : {"n", "r", "p", "dklen"}) {
        tampered = json;
        tampered["crypto"]["kdfparams"][field] = 0;
        rejects(tampered);
        tampered["crypto"]["kdfparams"][field] = 0xffffffff;
        rejects(tampered);
    }
    tampered = json; tampered["version"] = 2; rejects(tampered);
    tampered = json; tampered["crypto"]["kdf"] = "pbkdf2"; rejects(tampered);
    tampered = json; tampered["crypto"]["cipherparams"]["iv"] = "00"; rejects(tampered);
    tampered = json; tampered["crypto"]["ciphertext"] = "zz"; rejects(tampered);
    tampered = json; tampered["crypto"]["mac"] = "00"; rejects(tampered);
    rejects(nlohmann::json::object());
    auto invalidJson = DATA("7b");
    EXPECT_EQ(TWDataScryptEncryptionDecrypt(invalidJson.get(), password.get()), nullptr);
}

TEST(TWDataScryptEncryption, EmptyDataAndPassword) {
    auto empty = WRAPD(TWDataCreateWithSize(0));
    auto encrypted = WRAPD(TWDataScryptEncryptionEncrypt(empty.get(), empty.get()));
    ASSERT_NE(encrypted, nullptr);
    auto decrypted = WRAPD(TWDataScryptEncryptionDecrypt(encrypted.get(), empty.get()));
    ASSERT_NE(decrypted, nullptr);
    EXPECT_EQ(TWDataSize(decrypted.get()), 0ul);
}
