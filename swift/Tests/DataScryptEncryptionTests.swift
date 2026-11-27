// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

import XCTest
import WalletCore

class DataScryptEncryptionTests: XCTestCase {
    func testBinaryRoundTrip() throws {
        let data = Data([0, 255, 1, 0, 128])
        let password = Data([112, 0, 255, 119])
        let encrypted = try XCTUnwrap(DataScryptEncryption.encrypt(data: data, password: password))
        XCTAssertEqual(DataScryptEncryption.decrypt(encryptedJson: encrypted, password: password), data)
    }

    func testEmptyPlaintext() throws {
        let data = Data()
        let password = Data("password".utf8)
        let encrypted = try XCTUnwrap(DataScryptEncryption.encrypt(data: data, password: password))
        XCTAssertEqual(DataScryptEncryption.decrypt(encryptedJson: encrypted, password: password), data)
    }
}
