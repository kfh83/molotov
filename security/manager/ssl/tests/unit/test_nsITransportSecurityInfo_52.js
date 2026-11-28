/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
"use strict";

// The 52 nsITransportSecurityInfo (errorMessage, failedCertChain) beside its
// later twin; plus the 52 nsICertTree and nsIContentSignatureVerifier.

do_get_profile();

add_task(function test_iids_and_constants() {
  equal(
    Ci.nsITransportSecurityInfo.number,
    "{216112d3-28bc-4671-b057-f98cc09ba1ea}"
  );
  equal(
    Ci.nsITransportSecurityInfo.TLS_VERSION_1_3,
    undefined,
    "153 constants are absent from the 52 interface"
  );
  equal(Ci.nsITransportSecurityInfo153.TLS_VERSION_1_3, 4);
  equal(
    Ci.nsIContentSignatureVerifier153.ContentSignatureProdRoot,
    1,
    "153 roots live on the twin"
  );
  equal(Ci.nsIContentSignatureVerifier.ContentSignatureProdRoot, undefined);
});

add_task(function test_cert_tree_52() {
  let certdb = Cc["@mozilla.org/security/x509certdb;1"].getService(
    Ci.nsIX509CertDB
  );
  addCertFromFile(certdb, "bad_certs/test-ca.pem", "CTu,u,u");
  let tree = Cc["@mozilla.org/security/nsCertTree;1"].createInstance(
    Ci.nsICertTree
  );
  ok(tree instanceof Ci.nsICertTree153);
  ok(tree instanceof Ci.nsITreeView);
  tree.loadCertsFromCache(certdb.getCerts(), Ci.nsIX509Cert.CA_CERT);
  ok(tree.rowCount > 0, "52 loadCertsFromCache takes an nsIX509CertList");
  tree.loadCerts(Ci.nsIX509Cert.CA_CERT);
  ok(tree.rowCount > 0, "52 loadCerts reads the certificate database");
});

add_task(function test_content_signature_52() {
  let verifier = Cc[
    "@mozilla.org/security/contentsignatureverifier;1"
  ].createInstance(Ci.nsIContentSignatureVerifier);
  ok(verifier instanceof Ci.nsIContentSignatureVerifier153);
  let verified = true;
  try {
    verified = verifier.verifyContentSignature("data", "p384ecdsa=AAAA", "", "x");
  } catch (e) {
    verified = false;
  }
  ok(!verified, "52 verifyContentSignature rejects a bad signature");
  throws(
    () => verifier.update("data"),
    /NS_ERROR_FAILURE/,
    "update needs a context"
  );
  throws(
    () => verifier.createContext("da", "p384ecdsa=AAAA", "", "x"),
    /NS_ERROR_FAILURE/,
    "52 createContext rejects a chain without certificates"
  );
  throws(
    () => verifier.createContext("da", "p384ecdsa=AAAA", "", "x"),
    /NS_ERROR_ALREADY_INITIALIZED/,
    "a verifier holds one context"
  );
  verifier.update("ta");
  let ended = true;
  try {
    ended = verifier.end();
  } catch (e) {
    ended = false;
  }
  ok(!ended, "an invalid signature does not verify");
});
