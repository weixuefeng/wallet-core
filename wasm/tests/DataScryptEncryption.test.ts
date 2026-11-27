// SPDX-License-Identifier: Apache-2.0

import "mocha";
import { assert } from "chai";
import { Buffer } from "buffer";

describe("DataScryptEncryption", () => {
  it("round trips arbitrary bytes through JSON", function () {
    this.timeout(60000);
    const { DataScryptEncryption } = globalThis.core;
    const data = Buffer.from([0, 255, 128, 1, 0]);
    const password = Buffer.from("password\u0000中文", "utf8");
    const encrypted = DataScryptEncryption.encrypt(data, password);
    assert.isNotNull(encrypted);
    assert.equal(JSON.parse(Buffer.from(encrypted!).toString("utf8")).version, 1);
    const decrypted = DataScryptEncryption.decrypt(encrypted!, password);
    assert.isNotNull(decrypted);
    assert.deepEqual(Buffer.from(decrypted!), data);
  });
});
