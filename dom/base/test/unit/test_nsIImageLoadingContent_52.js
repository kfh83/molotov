/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIImageLoadingContent and nsIObjectLoadingContent beside the
// later nsIImageLoadingContent153 and nsIObjectLoadingContent153.  Image and
// object elements are WebIDL objects: script reaches the members through the
// MozImageLoadingContent / MozObjectLoadingContent mixins; the XPCOM twins
// are checked for identity and constants.

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIImageLoadingContent.number,
    "{0357123d-9224-4d12-a47e-868c32689777}"
  );
  Assert.notEqual(
    Ci.nsIImageLoadingContent153.number,
    Ci.nsIImageLoadingContent.number
  );
  Assert.equal(Ci.nsIImageLoadingContent.CURRENT_REQUEST, 0);
  Assert.equal(Ci.nsIImageLoadingContent153.PENDING_REQUEST, 1);

  Assert.equal(
    Ci.nsIObjectLoadingContent.number,
    "{2eb3195e-3eea-4083-bb1d-d2d70fa35ccb}"
  );
  Assert.notEqual(
    Ci.nsIObjectLoadingContent153.number,
    Ci.nsIObjectLoadingContent.number
  );
  // 52 content types and plugin states.
  Assert.equal(Ci.nsIObjectLoadingContent.TYPE_PLUGIN, 2);
  Assert.equal(Ci.nsIObjectLoadingContent.TYPE_DOCUMENT, 3);
  Assert.equal(Ci.nsIObjectLoadingContent.TYPE_NULL, 4);
  Assert.equal(Ci.nsIObjectLoadingContent.PLUGIN_CLICK_TO_PLAY, 8);
  Assert.equal(Ci.nsIObjectLoadingContent.TYPE_FALLBACK, undefined);
  // 153 content types.
  Assert.equal(Ci.nsIObjectLoadingContent153.TYPE_DOCUMENT, 1);
  Assert.equal(Ci.nsIObjectLoadingContent153.TYPE_FALLBACK, 2);
  Assert.equal(Ci.nsIObjectLoadingContent153.PLUGIN_ACTIVE, undefined);
});

add_task(function test_elements_answer_both() {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    let img = doc.createElement("img");
    Assert.ok(img instanceof Ci.nsIImageLoadingContent);
    Assert.ok(img instanceof Ci.nsIImageLoadingContent153);
    Assert.ok(img instanceof Ci.imgINotificationObserver);

    for (let tag of ["object", "embed"]) {
      let el = doc.createElement(tag);
      Assert.ok(el instanceof Ci.nsIObjectLoadingContent, tag);
      Assert.ok(el instanceof Ci.nsIObjectLoadingContent153, tag);
    }
  } finally {
    browser.close();
  }
});
