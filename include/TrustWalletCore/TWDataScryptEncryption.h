// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"
#include "TWData.h"

TW_EXTERN_C_BEGIN

/// Password-based encryption of arbitrary bytes, independent of wallet keys.
TW_EXPORT_STRUCT
struct TWDataScryptEncryption {
    uint8_t unused;
};

/// Encrypts arbitrary bytes into a UTF-8 JSON envelope containing version and crypto.
/// Uses Scrypt (N=262144, r=8, p=1, dklen=32), AES-128-CTR and the Keccak-256 keystore MAC.
/// Generates a fresh 32-byte salt and 16-byte IV on each call. Requires about 256 MiB
/// of working memory; callers should run this operation off the UI thread.
/// The keystore MAC authenticates ciphertext, not the IV or envelope metadata.
///
/// \param data plaintext bytes, including empty or binary data. Owned by the caller.
/// \param password password bytes, interpreted without text conversion. Owned by the caller.
/// \return JSON bytes, or null on failure. Caller must free with TWDataDelete.
TW_EXPORT_STATIC_METHOD
TWData* _Nullable TWDataScryptEncryptionEncrypt(TWData* _Nonnull data, TWData* _Nonnull password);

/// Decrypts a version 1 JSON envelope produced by encrypt, preserving all bytes.
/// Only the fixed Scrypt/AES parameters documented above are accepted.
///
/// \param encryptedJson encrypted UTF-8 JSON bytes. Owned by the caller.
/// \param password password bytes. Owned by the caller.
/// \return plaintext bytes, or null for an invalid envelope or incorrect password.
/// Empty plaintext returns a non-null, zero-length result. Caller must free with TWDataDelete.
TW_EXPORT_STATIC_METHOD
TWData* _Nullable TWDataScryptEncryptionDecrypt(TWData* _Nonnull encryptedJson, TWData* _Nonnull password);

TW_EXTERN_C_END
