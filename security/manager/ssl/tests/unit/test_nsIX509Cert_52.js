/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
"use strict";

// The 52 certificate interfaces keep their 52 IIDs and members; the later
// declarations are the ...153 twins on the same objects.

do_get_profile();

const certdb = Cc["@mozilla.org/security/x509certdb;1"].getService(
  Ci.nsIX509CertDB
);

function loadCertBase64() {
  let pem = readFile(do_get_file("bad_certs/default-ee.pem", false));
  return pemToBase64(pem);
}

add_task(function test_iids() {
  equal(Ci.nsIX509Cert.number, "{bdc3979a-5422-4cd5-8589-696b6e96ea83}");
  equal(Ci.nsIX509CertDB.number, "{5c16cd9b-5a73-47f1-ab0f-11ede7495cce}");
  equal(
    Ci.nsIX509CertValidity.number,
    "{e701dfd8-1dd1-11b2-a172-ffa6cc6156ad}"
  );
  equal(Ci.nsIX509CertList.number, "{ae74cda5-cd2f-473f-96f5-f0b7fff62c68}");
  equal(Ci.nsICertTree.number, "{55d5ad6b-5572-47fe-941c-f01fe723659e}");
  equal(Ci.nsICertTreeItem.number, "{d0180863-606e-49e6-8324-cf45ed4dd891}");
  equal(
    Ci.nsICertOverrideService.number,
    "{be019e47-22fc-4355-9f16-9ab047d6742d}"
  );
  equal(
    Ci.nsICertificateDialogs.number,
    "{da871dab-f69e-4173-ab26-99fcd47b0e85}"
  );
  equal(
    Ci.nsITransportSecurityInfo.number,
    "{216112d3-28bc-4671-b057-f98cc09ba1ea}"
  );
  equal(
    Ci.nsIContentSignatureVerifier.number,
    "{45a5fe2f-c350-4b86-962d-02d5aaaa955a}"
  );
  equal(
    Ci.nsICertVerificationCallback.number,
    "{49e16fc8-efac-4f57-8361-956ef6b960a4}"
  );
  equal(
    Ci.nsIOpenSignedAppFileCallback.number,
    "{fc2b60e5-9a07-47c2-a2cd-b83b68a660ac}"
  );
  ok(Ci.nsIVerifySignedDirectoryCallback, "52 directory callback exists");
  ok(Ci.nsIVerifySignedManifestCallback, "52 manifest callback exists");
  ok(Ci.nsIContentSignatureReceiverCallback, "52 receiver callback exists");
  for (let name of [
    "nsIX509Cert",
    "nsIX509CertDB",
    "nsIX509CertValidity",
    "nsICertTree",
    "nsICertTreeItem",
    "nsICertOverrideService",
    "nsICertificateDialogs",
    "nsITransportSecurityInfo",
    "nsIContentSignatureVerifier",
    "nsICertVerificationCallback",
    "nsIOpenSignedAppFileCallback",
  ]) {
    ok(Ci[name + "153"], `${name}153 exists`);
    notEqual(Ci[name].number, Ci[name + "153"].number, `${name} twins differ`);
  }
  equal(Ci.nsIX509Cert.CMS_CHAIN_MODE_CertChain, 2);
  equal(Ci.nsIX509CertDB.TRUSTED_OBJSIGN, 4);
  equal(Ci.nsIX509CertDB.verifyUsageTLSServer, undefined);
  equal(Ci.nsIX509CertDB153.verifyUsageTLSServer, 1);
  equal(Ci.nsICertOverrideService.ERROR_TIME, 4);
});

add_task(function test_cert_52_members() {
  let cert = certdb.constructX509FromBase64(loadCertBase64());
  ok(cert instanceof Ci.nsIX509Cert);
  ok(cert instanceof Ci.nsIX509Cert153);

  let length = {};
  let der = cert.getRawDER(length);
  equal(der.length, length.value, "52 getRawDER fills the out count");
  deepEqual(der, cert.getRawDER153(), "both getRawDER forms agree");

  let addresses = cert.getEmailAddresses({});
  ok(Array.isArray(addresses), "52 getEmailAddresses returns an array");

  equal(typeof cert.windowTitle, "string");
  equal(typeof cert.isSelfSigned, "boolean");
  ok(cert.equals(cert), "a certificate equals itself");
  ok(cert.getChain().length >= 1, "52 getChain returns the certificate");

  let validity = cert.validity.QueryInterface(Ci.nsIX509CertValidity);
  equal(typeof validity.notBeforeGMT, "string");
  ok(validity.notBeforeGMT.length > 0, "52 formatted validity is present");
  ok(validity.QueryInterface(Ci.nsIX509CertValidity153).notAfter > 0);
});

add_task(function test_certdb_52_members() {
  let base64 = loadCertBase64();
  let der = atob(base64);
  let cert = certdb.constructX509(der, der.length);
  ok(cert instanceof Ci.nsIX509Cert, "52 constructX509 takes a string");

  let chain = {};
  let hasEV = {};
  let error = certdb.verifyCertNow(
    cert,
    2 /* certificateUsageSSLServer */,
    Ci.nsIX509CertDB.FLAG_LOCAL_ONLY,
    null,
    chain,
    hasEV
  );
  equal(typeof error, "number", "52 verifyCertNow returns a PRErrorCode");

  let list = certdb.getCerts();
  ok(list instanceof Ci.nsIX509CertList, "52 getCerts returns a list");
  let enumerator = list.getEnumerator();
  let count = 0;
  while (enumerator.hasMoreElements()) {
    enumerator.getNext().QueryInterface(Ci.nsIX509Cert);
    count++;
  }
  equal(count, certdb.getCerts153().length);
});
