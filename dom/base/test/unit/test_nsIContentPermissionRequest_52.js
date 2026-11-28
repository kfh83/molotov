/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIContentPermissionType, nsIContentPermissionRequest and the
// restored nsIContentPermissionRequester/-RequestCallback, beside the later
// 153 twins.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIContentPermissionType.number,
    "{ef4db3b8-ca9c-4b1d-8f81-fd88ec32af13}"
  );
  Assert.equal(
    Ci.nsIContentPermissionRequest.number,
    "{875733da-0ac0-4a26-8c76-70a30876be46}"
  );
  Assert.equal(
    Ci.nsIContentPermissionRequester.number,
    "{f8577124-6a5f-486f-ae04-c5bcae911eb5}"
  );
  Assert.equal(
    Ci.nsIContentPermissionRequestCallback.number,
    "{5fb5bb60-7069-11e4-9803-0800200c9a66}"
  );
  Assert.notEqual(
    Ci.nsIContentPermissionRequest153.number,
    Ci.nsIContentPermissionRequest.number
  );
  Assert.notEqual(
    Ci.nsIContentPermissionType153.number,
    Ci.nsIContentPermissionType.number
  );
});

add_task(function test_js_request_through_both_twins() {
  let callbackResult = null;
  let requester = {
    onVisibilityChange: null,
    getVisibility(callback) {
      callback.notifyVisibility(true);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIContentPermissionRequester"]),
  };
  let request = {
    types: Cc["@mozilla.org/array;1"].createInstance(Ci.nsIArray),
    principal: Services.scriptSecurityManager.getSystemPrincipal(),
    topLevelPrincipal: Services.scriptSecurityManager.getSystemPrincipal(),
    window: null,
    element: null,
    element153: null,
    requester,
    cancelled: false,
    cancel() {
      this.cancelled = true;
    },
    allow() {},
    QueryInterface: ChromeUtils.generateQI([
      "nsIContentPermissionRequest",
      "nsIContentPermissionRequest153",
    ]),
  };
  let req52 = request.QueryInterface(Ci.nsIContentPermissionRequest);
  Assert.ok(req52.QueryInterface(Ci.nsIContentPermissionRequest153));
  req52.requester.getVisibility({
    notifyVisibility(visible) {
      callbackResult = visible;
    },
  });
  Assert.equal(callbackResult, true);
  req52.cancel();
  Assert.ok(request.cancelled);
});
