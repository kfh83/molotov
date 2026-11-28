/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWebProgressListener and nsIWebProgressListener2 are declared as in
// Firefox 52. The later members live on nsIWebProgressListener153 and
// nsIWebProgressListener2153, which derive from the 52 listener.

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

const STATE_IS_SECURE = 0x2;
const STATE_BLOCKED_TRACKING_CONTENT = 0x1000;
const STATE_LOADED_TRACKING_CONTENT = 0x2000;

function newFilter() {
  return Cc["@mozilla.org/appshell/component/browser-status-filter;1"]
    .createInstance(Ci.nsIWebProgress)
    .QueryInterface(Ci.nsIWebProgressListener2);
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIWebProgressListener.number,
    "{a9df523b-efe2-421e-9d8e-3d7f807dda4c}"
  );
  Assert.equal(
    Ci.nsIWebProgressListener2.number,
    "{dde39de0-e4e0-11da-8ad9-0800200c9a66}"
  );
  Assert.notEqual(
    Ci.nsIWebProgressListener153.number,
    Ci.nsIWebProgressListener.number
  );
  Assert.notEqual(
    Ci.nsIWebProgressListener2153.number,
    Ci.nsIWebProgressListener2.number
  );

  // 52-only constants.
  const wpl = Ci.nsIWebProgressListener;
  Assert.equal(wpl.STATE_BLOCKED_TRACKING_CONTENT, 0x1000);
  Assert.equal(wpl.STATE_LOADED_TRACKING_CONTENT, 0x2000);
  Assert.equal(wpl.STATE_SECURE_HIGH, 0x40000);
  Assert.equal(wpl.STATE_SECURE_MED, 0x10000);
  Assert.equal(wpl.STATE_SECURE_LOW, 0x20000);

  // 153-only constants are not on the 52 interface.
  Assert.equal(wpl.STATE_IS_REDIRECTED_DOCUMENT, undefined);
  Assert.equal(wpl.STATE_COOKIES_LOADED, undefined);
  Assert.equal(wpl.STATE_LOADED_LEVEL_1_TRACKING_CONTENT, undefined);
  Assert.equal(wpl.LOCATION_CHANGE_RELOAD, undefined);

  // The derived twin has its own constants and inherits the 52 ones.
  const wpl153 = Ci.nsIWebProgressListener153;
  Assert.equal(wpl153.STATE_IS_REDIRECTED_DOCUMENT, 0x00100000);
  Assert.equal(wpl153.STATE_LOADED_LEVEL_1_TRACKING_CONTENT, 0x2000);
  Assert.equal(wpl153.LOCATION_CHANGE_SESSION_STORE, 0x10);
  Assert.equal(wpl153.STATE_BLOCKED_TRACKING_CONTENT, 0x1000);
  Assert.equal(wpl153.STATE_START, wpl.STATE_START);
});

add_task(function test_fresh_52_wrapper() {
  // nsPrefetchService implements nsIWebProgressListener153 and has no class
  // info, so a fresh wrapper only shows what was asked for.
  const listener = Cc["@mozilla.org/prefetch-service;1"].getService(
    Ci.nsIWebProgressListener
  );
  Assert.ok("onStateChange" in listener);
  Assert.ok("onSecurityChange" in listener);
  Assert.ok(!("onContentBlockingEvent" in listener));

  const listener153 = listener.QueryInterface(Ci.nsIWebProgressListener153);
  Assert.ok("onContentBlockingEvent" in listener153);
  listener153.onContentBlockingEvent(null, null, 0);
});

add_task(function test_tracking_bits_fold_into_security_for_52_listeners() {
  const filter = newFilter();
  const calls = [];
  const listener52 = {
    onSecurityChange(webProgress, request, state) {
      calls.push(["security", state]);
    },
    onContentBlockingEvent() {
      calls.push(["contentBlocking"]);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIWebProgressListener"]),
  };
  filter.addProgressListener(listener52, Ci.nsIWebProgress.NOTIFY_ALL);

  filter.onSecurityChange(null, null, STATE_IS_SECURE);
  Assert.deepEqual(calls, [["security", STATE_IS_SECURE]]);

  calls.length = 0;
  filter
    .QueryInterface(Ci.nsIWebProgressListener153)
    .onContentBlockingEvent(null, null, STATE_BLOCKED_TRACKING_CONTENT);
  Assert.deepEqual(calls, [
    ["security", STATE_IS_SECURE | STATE_BLOCKED_TRACKING_CONTENT],
  ]);

  // Later security changes keep the tracking bits of the document.
  calls.length = 0;
  filter.onSecurityChange(null, null, STATE_IS_SECURE);
  Assert.deepEqual(calls, [
    ["security", STATE_IS_SECURE | STATE_BLOCKED_TRACKING_CONTENT],
  ]);

  // Events without tracking bits do not reach a 52 listener.
  calls.length = 0;
  filter
    .QueryInterface(Ci.nsIWebProgressListener153)
    .onContentBlockingEvent(
      null,
      null,
      Ci.nsIWebProgressListener153.STATE_COOKIES_LOADED
    );
  Assert.deepEqual(calls, []);

  filter.removeProgressListener(listener52);
});

add_task(function test_153_listeners_get_content_blocking_events() {
  const filter = newFilter();
  const calls = [];
  const listener153 = {
    onSecurityChange(webProgress, request, state) {
      calls.push(["security", state]);
    },
    onContentBlockingEvent(webProgress, request, event) {
      calls.push(["contentBlocking", event]);
    },
    QueryInterface: ChromeUtils.generateQI([
      "nsIWebProgressListener",
      "nsIWebProgressListener153",
    ]),
  };
  filter.addProgressListener(listener153, Ci.nsIWebProgress153.NOTIFY_ALL);

  filter.onSecurityChange(null, null, STATE_IS_SECURE);
  filter
    .QueryInterface(Ci.nsIWebProgressListener153)
    .onContentBlockingEvent(null, null, STATE_LOADED_TRACKING_CONTENT);
  Assert.deepEqual(calls, [
    ["security", STATE_IS_SECURE],
    ["contentBlocking", STATE_LOADED_TRACKING_CONTENT],
  ]);

  // Removing through the 153 twin finds the listener added through the 52
  // one: nothing is delivered afterwards.
  filter
    .QueryInterface(Ci.nsIWebProgress153)
    .removeProgressListener(
      listener153.QueryInterface(Ci.nsIWebProgressListener153)
    );
  calls.length = 0;
  filter.onSecurityChange(null, null, STATE_IS_SECURE);
  Assert.deepEqual(calls, []);
});

add_task(function test_refresh_attempted() {
  const filter = newFilter();
  const uri = NetUtil.newURI("http://example.com/");
  let seen = null;
  const listener52 = {
    onRefreshAttempted(webProgress, refreshURI, millis, sameURI) {
      seen = [refreshURI.spec, millis, sameURI];
      return false;
    },
    QueryInterface: ChromeUtils.generateQI([
      "nsIWebProgressListener",
      "nsIWebProgressListener2",
    ]),
  };
  filter.addProgressListener(listener52, Ci.nsIWebProgress.NOTIFY_ALL);

  // The 52 member takes a signed delay.
  Assert.ok(!filter.onRefreshAttempted(null, uri, 1500, false));
  Assert.deepEqual(seen, ["http://example.com/", 1500, false]);

  // The 153 member is onRefreshAttempted153 and reaches the 52 listener with
  // the same delay.
  seen = null;
  const filter2153 = filter.QueryInterface(Ci.nsIWebProgressListener2153);
  Assert.ok(!filter2153.onRefreshAttempted153(null, uri, 250, true));
  Assert.deepEqual(seen, ["http://example.com/", 250, true]);

  filter.removeProgressListener(listener52);
});
