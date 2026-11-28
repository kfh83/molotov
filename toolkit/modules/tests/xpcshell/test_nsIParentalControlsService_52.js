/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIParentalControlsService is declared as in Firefox 52, with the URI
// override requests; nsIParentalControlsService153 is the later declaration
// without them, implemented by the same object.

add_task(function test_parental_controls_52() {
  Assert.equal(
    Ci.nsIParentalControlsService.number,
    "{2e97e5dd-467b-4aea-a1bb-6773c0f2beb0}"
  );
  Assert.notEqual(
    Ci.nsIParentalControlsService153.number,
    Ci.nsIParentalControlsService.number
  );

  let pc = Cc["@mozilla.org/parental-controls-service;1"].getService(
    Ci.nsIParentalControlsService
  );
  Assert.ok("requestURIOverride" in pc);
  Assert.ok("requestURIOverrides" in pc);
  Assert.equal(typeof pc.parentalControlsEnabled, "boolean");

  if (!pc.parentalControlsEnabled) {
    Assert.throws(
      () => pc.requestURIOverride(Services.io.newURI("https://example.com/")),
      /NS_ERROR_NOT_AVAILABLE/
    );
  }

  let pc153 = pc.QueryInterface(Ci.nsIParentalControlsService153);
  Assert.equal(pc153.parentalControlsEnabled, pc.parentalControlsEnabled);
  Assert.equal(Ci.nsIParentalControlsService153.DOWNLOAD, 1);
});
