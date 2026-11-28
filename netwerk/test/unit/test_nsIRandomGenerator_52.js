// nsIRandomGenerator is declared as in Firefox 52 (generateRandomBytes only).
// The later declaration lives on as nsIRandomGenerator153, which adds
// generateRandomBytesInto, implemented by the same object.

"use strict";

function run_test() {
  do_get_profile();

  Assert.equal(
    Ci.nsIRandomGenerator.number,
    "{2362d97a-747a-4576-8863-697667309209}"
  );
  Assert.notEqual(
    Ci.nsIRandomGenerator153.number,
    Ci.nsIRandomGenerator.number
  );

  const rg = Cc["@mozilla.org/security/random-generator;1"].createInstance(
    Ci.nsIRandomGenerator
  );
  Assert.ok("generateRandomBytes" in rg);
  Assert.ok(!("generateRandomBytesInto" in rg));

  const bytes = rg.generateRandomBytes(32);
  Assert.equal(bytes.length, 32);
  Assert.ok(bytes.every(b => b >= 0 && b <= 255));

  Assert.ok(rg instanceof Ci.nsIRandomGenerator153);
  Assert.ok("generateRandomBytesInto" in rg);
  rg.generateRandomBytesInto(new Array(8).fill(0), 8);
  Assert.equal(rg.generateRandomBytes(4).length, 4);
}
