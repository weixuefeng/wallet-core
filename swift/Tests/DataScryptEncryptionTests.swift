// SPDX-License-Identifier: Apache-2.0

import XCTest
import WalletCore

final class DataScryptEncryptionTests: XCTestCase {
    func testBinaryRoundTrip() throws {
        let data = Data([0, 255, 128, 1, 0])
        let password = Data("password\u{0000}中文".utf8)
        let encrypted = try XCTUnwrap(DataScryptEncryption.encrypt(data: data, password: password))
        XCTAssertEqual(DataScryptEncryption.decrypt(encryptedJson: encrypted, password: password), data)
    }
}
