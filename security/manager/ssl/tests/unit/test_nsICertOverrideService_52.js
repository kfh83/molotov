/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
"use strict";

// The 52 nsICertOverrideService (override bits, no origin attributes) and its
// later twin nsICertOverrideService153 on the same service.

add_task(function test_override_service_52() {
  equal(
    Ci.nsICertOverrideService.number,
    "{be019e47-22fc-4355-9f16-9ab047d6742d}"
  );
  let overrides = Cc["@mozilla.org/security/certoverride;1"].getService(
    Ci.nsICertOverrideService
  );
  ok(overrides instanceof Ci.nsICertOverrideService153);
  equal(Ci.nsICertOverrideService.ERROR_UNTRUSTED, 1);
  equal(Ci.nsICertOverrideService153.ERROR_UNTRUSTED, undefined);

  let cert = constructCertFromFile("bad_certs/default-ee.pem");
  overrides.rememberValidityOverride(
    "example.com",
    443,
    cert,
    Ci.nsICertOverrideService.ERROR_UNTRUSTED,
    true
  );

  let bits = {};
  let temporary = {};
  ok(
    overrides.hasMatchingOverride("example.com", 443, cert, bits, temporary),
    "52 hasMatchingOverride finds the override"
  );
  equal(bits.value, 7, "153 overrides report every 52 override bit");
  ok(temporary.value, "the override is temporary");
  ok(
    overrides.hasMatchingOverride153("example.com", 443, {}, cert, {}),
    "153 hasMatchingOverride153 finds it too"
  );

  let hashAlg = {};
  let fingerprint = {};
  ok(
    overrides.getValidityOverride(
      "example.com",
      443,
      hashAlg,
      fingerprint,
      {},
      {}
    )
  );
  equal(fingerprint.value, cert.sha256Fingerprint);
  equal(overrides.isCertUsedForOverrides(cert, true, true), 1);

  overrides.clearValidityOverride("example.com", 443);
  ok(!overrides.hasMatchingOverride153("example.com", 443, {}, cert, {}));
});
