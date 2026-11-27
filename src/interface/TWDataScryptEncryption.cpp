// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWDataScryptEncryption.h>

#include "Keystore/EncryptionParameters.h"

#include <algorithm>
#include <limits>

using TW::Data;
using TW::Keystore::EncryptedPayload;
using TW::Keystore::EncryptionParameters;
using TW::Keystore::ScryptParameters;
using nlohmann::json;

namespace {

constexpr int dataEnvelopeVersion = 1;
// The underlying AES and PBKDF2 routines take signed int lengths.
constexpr size_t maxDataScryptInputSize = std::numeric_limits<int>::max();

bool isDataEnvelopeInteger(const json& value, int expected) {
    return value.is_number_integer() && value == expected;
}

bool isDataEnvelopeHex(const std::string& value) {
    return value.size() % 2 == 0 &&
           value.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
}

bool isFixedDataEnvelopeHex(const json& value, size_t byteLength) {
    const auto& hex = value.get_ref<const std::string&>();
    return hex.size() == 2 * byteLength && isDataEnvelopeHex(hex);
}

bool isDataEnvelopeCrypto(const json& crypto) {
    if (crypto.at("cipher") != TW::Keystore::gAes128Ctr || crypto.at("kdf") != "scrypt") {
        return false;
    }

    const auto& kdf = crypto.at("kdfparams");
    const auto& ciphertext = crypto.at("ciphertext").get_ref<const std::string&>();
    return isDataEnvelopeInteger(kdf.at("n"), ScryptParameters::standardN) &&
           isDataEnvelopeInteger(kdf.at("r"), ScryptParameters::defaultR) &&
           isDataEnvelopeInteger(kdf.at("p"), ScryptParameters::standardP) &&
           isDataEnvelopeInteger(kdf.at("dklen"), ScryptParameters::defaultDesiredKeyLength) &&
           isFixedDataEnvelopeHex(kdf.at("salt"), 32) &&
           isFixedDataEnvelopeHex(crypto.at("cipherparams").at("iv"), TW::Keystore::gBlockSize) &&
           isFixedDataEnvelopeHex(crypto.at("mac"), 32) &&
           ciphertext.size() / 2 <= maxDataScryptInputSize && isDataEnvelopeHex(ciphertext);
}

} // namespace

TWData* _Nullable TWDataScryptEncryptionEncrypt(TWData* _Nonnull data, TWData* _Nonnull password) {
    const auto& plaintext = *static_cast<const Data*>(data);
    const auto& passwordBytes = *static_cast<const Data*>(password);
    if (plaintext.size() > maxDataScryptInputSize || passwordBytes.size() > maxDataScryptInputSize) {
        return nullptr;
    }

    try {
        const auto params = EncryptionParameters::getPreset(TWStoredKeyEncryptionLevelStandard);
        const EncryptedPayload payload(passwordBytes, plaintext, params);
        const json envelope = {{"version", dataEnvelopeVersion}, {"crypto", payload.json()}};
        const auto serialized = envelope.dump();
        return new Data(serialized.begin(), serialized.end());
    } catch (...) {
        return nullptr;
    }
}

TWData* _Nullable TWDataScryptEncryptionDecrypt(TWData* _Nonnull encryptedJson, TWData* _Nonnull password) {
    const auto& bytes = *static_cast<const Data*>(encryptedJson);
    const auto& passwordBytes = *static_cast<const Data*>(password);
    // The JSON parser treats a raw NUL as end of input.
    if (passwordBytes.size() > maxDataScryptInputSize ||
        std::find(bytes.begin(), bytes.end(), 0) != bytes.end()) {
        return nullptr;
    }

    try {
        const auto envelope = json::parse(bytes.begin(), bytes.end());
        if (!isDataEnvelopeInteger(envelope.at("version"), dataEnvelopeVersion)) {
            return nullptr;
        }

        const auto& crypto = envelope.at("crypto");
        if (!isDataEnvelopeCrypto(crypto)) {
            return nullptr;
        }

        return new Data(EncryptedPayload(crypto).decrypt(passwordBytes));
    } catch (...) {
        return nullptr;
    }
}
