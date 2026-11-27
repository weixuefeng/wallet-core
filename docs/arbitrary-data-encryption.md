# Arbitrary data encryption

Use `TWDataScryptEncryption` to encrypt bytes without creating a wallet. Serialize application values to bytes first and use the same encoding when reading them back. For strings, use UTF-8 for both the data and password. The API preserves embedded zero bytes and accepts empty plaintext. Save the entire returned UTF-8 JSON for decryption.

The envelope contains `version: 1` and a keystore `crypto` object. It uses Scrypt with N=262144, r=8, p=1 and dklen=32, AES-128-CTR, and a Keccak-256 keystore MAC. Encryption generates a fresh 32-byte salt and 16-byte IV. Decryption checks these parameters and the hex fields before running Scrypt.

The keystore MAC authenticates the ciphertext only. Treat the IV and envelope metadata as unauthenticated, and use an authenticated container if every field needs tamper protection.

Both operations use about 256 MiB of working memory. Run them off the UI thread and limit concurrent operations on mobile and WASM. Invalid input and incorrect passwords return a nullable result. On success, empty plaintext returns a zero-length byte array.

## Bindings

Run `codegen/bin/codegen` to generate Swift, Java/JNI, Kotlin, and WASM bindings from the public C header. The newer Swift generator can also use the manifest in `codegen-v2/manifest`.

### Swift

```swift
let password = Data("my password".utf8)
let encrypted = DataScryptEncryption.encrypt(data: Data("任意数据".utf8), password: password)
let plaintext = encrypted.flatMap {
    DataScryptEncryption.decrypt(encryptedJson: $0, password: password)
}
```

### Java

```java
byte[] encrypted = DataScryptEncryption.encrypt(data, password);
byte[] plaintext = encrypted == null ? null : DataScryptEncryption.decrypt(encrypted, password);
```

### JavaScript and WASM

```javascript
const password = new TextEncoder().encode("my password");
const encrypted = core.DataScryptEncryption.encrypt(new Uint8Array([0, 255, 1]), password);
const plaintext = encrypted === null ? null : core.DataScryptEncryption.decrypt(encrypted, password);
```

### C and Dart FFI

Include `TrustWalletCore/TWDataScryptEncryption.h` or expose it through your FFI generator. If you have a Flutter project with `ffigen` configured for the wallet-core headers, rebuild the native library and run `dart run ffigen --config config.yaml` in that project.

Create input buffers with `TWDataCreateWithBytes` or use `TWDataCreateWithSize(0)` for empty input. Pass them to `TWDataScryptEncryptionEncrypt` or `TWDataScryptEncryptionDecrypt`. Check the result for null and read its length with `TWDataSize`. For a nonzero length, copy the bytes from `TWDataBytes` before deleting the result. The caller owns all input and output buffers and frees each allocation with `TWDataDelete`.

Run `tests --gtest_filter='TWDataScryptEncryption.*'` after building the native tests. The Swift and WASM suites also include binary round-trip tests.
