// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsICryptoHash is declared as in Firefox 52 (short constants, MD2);
// nsICryptoHash153 derives from it with the later constants and is answered
// by the same object.

function run_test() {
  equal(Ci.nsICryptoHash.number, "{1e5b7c43-4688-45ce-92e1-77ed931e3bbe}");
  notEqual(Ci.nsICryptoHash153.number, Ci.nsICryptoHash.number);
  equal(Ci.nsICryptoHash.MD2, 1);
  equal(Ci.nsICryptoHash.SHA256, 4);
  equal(Ci.nsICryptoHash153.SHA256, 4);

  let hash = Cc["@mozilla.org/security/hash;1"].createInstance(
    Ci.nsICryptoHash
  );
  throws(
    () => hash.init(Ci.nsICryptoHash.MD2),
    /NS_ERROR_ILLEGAL_VALUE/,
    "MD2 is unsupported"
  );
  throws(() => hash.initWithString("md2"), /NS_ERROR_ILLEGAL_VALUE/);

  let data = [0x61, 0x62, 0x63];
  hash.init(Ci.nsICryptoHash.SHA256);
  hash.update(data, data.length);
  equal(hash.finish(true), "ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=");

  let hash153 = hash.QueryInterface(Ci.nsICryptoHash153);
  ok(hash153 instanceof Ci.nsICryptoHash);
  hash153.initWithString("md5");
  hash153.update(data, data.length);
  equal(hash153.finish(true), "kAFQmDzST7DWlj99KOF/cg==");
}
