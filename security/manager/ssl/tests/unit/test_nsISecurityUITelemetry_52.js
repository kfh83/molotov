// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsISecurityUITelemetry is declared as in Firefox 52 with all its warning
// buckets; nsISecurityUITelemetry153 keeps only the later constants.

function run_test() {
  equal(
    Ci.nsISecurityUITelemetry.number,
    "{5d1acf82-223a-46fb-a8f3-a1b16e2ceb04}"
  );
  notEqual(
    Ci.nsISecurityUITelemetry153.number,
    Ci.nsISecurityUITelemetry.number
  );
  equal(Ci.nsISecurityUITelemetry.WARNING_CONFIRM_ADDON_INSTALL, 3);
  equal(Ci.nsISecurityUITelemetry.WARNING_GEOLOCATION_REQUEST, 46);
  equal(Ci.nsISecurityUITelemetry.WARNING_BAD_CERT_TOP_ADD_EXCEPTION_BASE, 76);
  equal(Ci.nsISecurityUITelemetry.WARNING_UNWANTED_PAGE_FRAME_IGNORE_WARNING, 99);
  equal(
    Ci.nsISecurityUITelemetry153.WARNING_CONFIRM_POST_TO_INSECURE_FROM_SECURE,
    9
  );
  ok(!("WARNING_GEOLOCATION_REQUEST" in Ci.nsISecurityUITelemetry153));
}
