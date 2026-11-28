// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsISiteSecurityService is declared as in Firefox 52 (header types and
// nsISocketProvider flags); the origin-attribute members live on
// nsISiteSecurityService153, which the same service implements.

do_get_profile();

function run_test() {
  equal(
    Ci.nsISiteSecurityService.number,
    "{275127f8-dbd7-4681-afbf-6df0c6587a01}"
  );
  notEqual(
    Ci.nsISiteSecurityService153.number,
    Ci.nsISiteSecurityService.number
  );

  let sss = Cc["@mozilla.org/ssservice;1"].getService(
    Ci.nsISiteSecurityService
  );
  ok("unsafeProcessHeader" in sss, "52 unsafeProcessHeader is present");
  ok("isSecureHost" in sss, "52 isSecureHost is present");
  ok(!("resetState" in sss), "153 resetState is absent");
  ok(!("processHeader153" in sss), "153 processHeader153 is absent");

  const HSTS = Ci.nsISiteSecurityService.HEADER_HSTS;
  const PRIVATE = Ci.nsISocketProvider.NO_PERMANENT_STORAGE;
  let uri = Services.io.newURI("https://sss-52.example.com");
  let privateURI = Services.io.newURI("https://sss-52-private.example.com");

  ok(!sss.isSecureURI(HSTS, uri, 0));
  sss.unsafeProcessHeader(HSTS, uri, "max-age=1000", 0);
  let cached = {};
  ok(sss.isSecureURI(HSTS, uri, 0, cached), "52 HSTS header is stored");
  ok(cached.value, "stored state is reported as cached");
  ok(sss.isSecureHost(HSTS, "sss-52.example.com", 0));
  ok(!sss.isSecureURI(HSTS, uri, PRIVATE), "private storage is separate");

  sss.unsafeProcessHeader(HSTS, privateURI, "max-age=1000", PRIVATE);
  ok(sss.isSecureURI(HSTS, privateURI, PRIVATE));
  ok(!sss.isSecureURI(HSTS, privateURI, 0));

  sss.removeState(HSTS, uri, 0);
  ok(!sss.isSecureURI(HSTS, uri, 0), "removeState clears the host");

  throws(
    () =>
      sss.processHeader(HSTS, uri, "max-age=1000", null, 0, {}, {}, {}),
    /NS_ERROR_ILLEGAL_VALUE/,
    "processHeader requires an SSL status"
  );
  throws(
    () =>
      sss.unsafeProcessHeader(
        Ci.nsISiteSecurityService.HEADER_HPKP,
        uri,
        'max-age=1000; pin-sha256="AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA="',
        0
      ),
    /NS_ERROR_NOT_IMPLEMENTED/,
    "HPKP headers are no longer processed"
  );

  let sss153 = sss.QueryInterface(Ci.nsISiteSecurityService153);
  ok("resetState" in sss153);
  sss153.processHeader153(uri, "max-age=1000");
  ok(sss153.isSecureURI153(uri));
  ok(sss.isSecureURI(HSTS, uri, 0), "both twins share the state");
  sss153.resetState(uri);
  ok(!sss153.isSecureURI153(uri));
}
