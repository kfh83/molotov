// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsINSSErrorsService is declared as in Firefox 52; getErrorName and
// isErrorOverridable live on nsINSSErrorsService153, which the same service
// implements.

// Error names come from NSS's error tables, which NSS installs when it
// initializes (in 52 as well).
do_get_profile();
Cc["@mozilla.org/psm;1"].getService(Ci.nsISupports);

function run_test() {
  equal(
    Ci.nsINSSErrorsService.number,
    "{12f60021-e14b-4020-99d1-ed2c795be66a}"
  );
  notEqual(Ci.nsINSSErrorsService153.number, Ci.nsINSSErrorsService.number);

  let nssErrors = Cc["@mozilla.org/nss_errors_service;1"].getService(
    Ci.nsINSSErrorsService
  );
  ok(!("getErrorName" in nssErrors), "153 getErrorName is absent");
  ok(!("isErrorOverridable" in nssErrors), "153 isErrorOverridable is absent");

  let untrusted = nssErrors.getXPCOMFromNSSError(SEC_ERROR_UNTRUSTED_CERT);
  ok(nssErrors.isNSSErrorCode(SEC_ERROR_UNTRUSTED_CERT));
  equal(
    nssErrors.getErrorClass(untrusted),
    Ci.nsINSSErrorsService.ERROR_CLASS_BAD_CERT
  );
  ok(nssErrors.getErrorMessage(untrusted).length);

  let nssErrors153 = nssErrors.QueryInterface(Ci.nsINSSErrorsService153);
  equal(nssErrors153.getErrorName(untrusted), "SEC_ERROR_UNTRUSTED_CERT");
  // An untrusted certificate cannot be overridden; an unknown issuer can.
  ok(!nssErrors153.isErrorOverridable(untrusted));
  ok(
    nssErrors153.isErrorOverridable(
      nssErrors.getXPCOMFromNSSError(SEC_ERROR_UNKNOWN_ISSUER)
    )
  );
}
