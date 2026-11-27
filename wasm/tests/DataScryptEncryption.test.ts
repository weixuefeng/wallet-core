// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

import "mocha";
import { assert } from "chai";

describe("DataScryptEncryption", () => {
  it("round-trips binary data and rejects an incorrect password", () => {
    const { DataScryptEncryption } = globalThis.core;
    const data = new Uint8Array([0, 255, 1, 0, 128]);
    const password = new Uint8Array([112, 0, 255, 119]);
    const encrypted = DataScryptEncryption.encrypt(data, password);
    if (encrypted == null) {
      throw new Error("Encryption returned an empty result");
    }
    assert.deepEqual(DataScryptEncryption.decrypt(encrypted, password), data);
    assert.isNull(DataScryptEncryption.decrypt(encrypted, new Uint8Array([112])));
    assert.isNull(DataScryptEncryption.decrypt(new Uint8Array([123]), password));
  }).timeout(30000);
});
