/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */
"use strict";

// nsICaptivePortalDetector is declared as in Firefox 52 (wstring arguments);
// the later declaration (AString arguments) lives on
// nsICaptivePortalDetector153. The JS detector implements both.

const kInterfaceName = "wifi52";

var step = 0;

function xhr_handler(metadata, response) {
  response.setStatusLine(metadata.httpVersion, 200, "OK");
  response.setHeader("Cache-Control", "no-cache", false);
  response.setHeader("Content-Type", "text/plain", false);
  response.write("true");
}

function fakeUIResponse() {
  Services.obs.addObserver(function observe(subject, topic) {
    if (topic == "captive-portal-login") {
      do_throw("should not receive captive-portal-login event");
    }
  }, "captive-portal-login");
}

function test_detector_52() {
  Assert.equal(
    Ci.nsICaptivePortalDetector.number,
    "{2f827c5a-f551-477f-af09-71adbfbd854a}"
  );
  Assert.notEqual(
    Ci.nsICaptivePortalDetector153.number,
    Ci.nsICaptivePortalDetector.number
  );

  const detector = Cc["@mozilla.org/toolkit/captive-detector;1"].createInstance(
    Ci.nsICaptivePortalDetector
  );
  Assert.ok(detector.QueryInterface(Ci.nsICaptivePortalDetector153));

  do_test_pending();
  let callback = {
    QueryInterface: ChromeUtils.generateQI(["nsICaptivePortalCallback"]),
    prepare() {
      Assert.equal(++step, 1);
      detector.finishPreparation(kInterfaceName);
    },
    complete(success) {
      Assert.equal(++step, 2);
      Assert.ok(success);
      detector.abort(kInterfaceName);
      gServer.stop(do_test_finished);
    },
  };

  detector.checkCaptivePortal(kInterfaceName, callback);
}

function run_test() {
  run_captivedetect_test(xhr_handler, fakeUIResponse, test_detector_52);
}
