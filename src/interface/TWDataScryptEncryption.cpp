// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2026 Trust Wallet.

#include <TrustWalletCore/TWDataScryptEncryption.h>

#include "Keystore/EncryptionParameters.h"
#include "memory/memzero_wrapper.h"

#include <limits>

using namespace TW;
using namespace TW::Keystore;

TWData* _Nullable TWDataScryptEncryptionEncrypt(TWData* _Nonnull data, TWData* _Nonnull password) {
    try {
        if (TWDataSize(data) > static_cast<size_t>(std::numeric_limits<int>::max())) {
            return nullptr;
        }
        const auto& plaintext = *reinterpret_cast<const Data*>(data);
        const auto& secret = *reinterpret_cast<const Data*>(password);
        const EncryptedPayload payload(secret, plaintext,
            AESParameters::AESParametersFromEncryption(TWStoredKeyEncryptionAes128Ctr),
            ScryptParameters::standard());
        const auto json = nlohmann::json{{"version", 1}, {"crypto", payload.json()}}.dump();
        return TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(json.data()), json.size());
    } catch (...) {
        return nullptr;
    }
}

TWData* _Nullable TWDataScryptEncryptionDecrypt(TWData* _Nonnull encryptedJson, TWData* _Nonnull password) {
    try {
        const auto& bytes = *reinterpret_cast<const Data*>(encryptedJson);
        const auto json = nlohmann::json::parse(bytes.begin(), bytes.end());
        if (!json.is_object() || !json.at("version").is_number_integer() || json.at("version") != 1) {
            return nullptr;
        }
        const auto& crypto = json.at("crypto");
        const auto& kdf = crypto.at("kdfparams");
        // Check before constructing legacy parsers or running Scrypt. In particular,
        // zero r/p and attacker-controlled resource costs must never reach Scrypt.
        if (crypto.at("kdf") != "scrypt" || crypto.at("cipher") != "aes-128-ctr" ||
            kdf.at("n") != ScryptParameters::standardN ||
            kdf.at("r") != ScryptParameters::defaultR ||
            kdf.at("p") != ScryptParameters::standardP ||
            kdf.at("dklen") != ScryptParameters::defaultDesiredKeyLength) {
            return nullptr;
        }
        const auto validHex = [](const nlohmann::json& value, size_t size, bool exact) {
            if (!value.is_string()) return false;
            const auto& text = value.get_ref<const std::string&>();
            if (text.size() % 2 != 0 || (exact && text.size() != size * 2) ||
                (!exact && text.size() / 2 > static_cast<size_t>(std::numeric_limits<int>::max()))) return false;
            return text.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
        };
        if (!validHex(kdf.at("salt"), 32, true) ||
            !validHex(crypto.at("cipherparams").at("iv"), 16, true) ||
            !validHex(crypto.at("mac"), 32, true) ||
            !validHex(crypto.at("ciphertext"), 0, false)) {
            return nullptr;
        }
        const EncryptedPayload payload(crypto);
        const ZeroizingData plaintext(payload.decrypt(*reinterpret_cast<const Data*>(password)));
        return TWDataCreateWithBytes(plaintext.get().data(), plaintext.get().size());
    } catch (...) {
        return nullptr;
    }
}
