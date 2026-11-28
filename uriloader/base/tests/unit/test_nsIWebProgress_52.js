/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWebProgress is declared as in Firefox 52 (with DOMWindowID, NOTIFY_ALL
// 0x1ff). The later members live on nsIWebProgress153, which derives from it.

function newListener(calls, ifaces) {
  return {
    onStatusChange(webProgress, request, status, message) {
      calls.push(message);
    },
    QueryInterface: ChromeUtils.generateQI(ifaces),
  };
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIWebProgress.number,
    "{c4d64640-b332-4db6-a2a5-e08566000dc9}"
  );
  Assert.notEqual(Ci.nsIWebProgress153.number, Ci.nsIWebProgress.number);

  Assert.equal(Ci.nsIWebProgress.NOTIFY_ALL, 0x1ff);
  Assert.equal(Ci.nsIWebProgress.NOTIFY_CONTENT_BLOCKING, undefined);
  Assert.equal(Ci.nsIWebProgress153.NOTIFY_ALL, 0x3ff);
  Assert.equal(Ci.nsIWebProgress153.NOTIFY_CONTENT_BLOCKING, 0x200);
  Assert.equal(Ci.nsIWebProgress153.NOTIFY_SECURITY, 0x40);
});

add_task(function test_fresh_52_wrapper() {
  // The doc loader service has no class info: a fresh wrapper only shows the
  // 52 interface.
  const webProgress = Cc["@mozilla.org/docloaderservice;1"].getService(
    Ci.nsIWebProgress
  );
  Assert.ok("DOMWindowID" in webProgress);
  Assert.ok("isLoadingDocument" in webProgress);
  Assert.ok(!("browsingContext" in webProgress));
  Assert.ok(!("documentRequest" in webProgress));
  Assert.ok(!("target" in webProgress));

  // The root doc loader has no window.
  Assert.throws(() => webProgress.DOMWindowID, /NS_/);

  const webProgress153 = webProgress.QueryInterface(Ci.nsIWebProgress153);
  Assert.equal(webProgress153.browsingContext, null);
  Assert.equal(webProgress153.documentRequest, null);
  Assert.ok(webProgress153.target);
});

add_task(function test_listener_store_identity() {
  const webProgress = Cc["@mozilla.org/docloaderservice;1"].getService(
    Ci.nsIWebProgress
  );
  const webProgress153 = webProgress.QueryInterface(Ci.nsIWebProgress153);

  // A JS listener implementing both twins: added through the 52 interface,
  // duplicate adds through the 153 one fail, and removal through the 153 one
  // works.
  const calls = [];
  const listener = newListener(calls, [
    "nsIWebProgressListener",
    "nsIWebProgressListener153",
    "nsISupportsWeakReference",
  ]);
  webProgress.addProgressListener(listener, Ci.nsIWebProgress.NOTIFY_STATUS);
  Assert.throws(
    () =>
      webProgress153.addProgressListener(
        listener.QueryInterface(Ci.nsIWebProgressListener153),
        Ci.nsIWebProgress153.NOTIFY_ALL
      ),
    /NS_ERROR_FAILURE/
  );
  webProgress153.removeProgressListener(
    listener.QueryInterface(Ci.nsIWebProgressListener153)
  );
  Assert.throws(
    () => webProgress.removeProgressListener(listener),
    /NS_ERROR_FAILURE/
  );

  // A native listener with two nsIWebProgressListener subobjects (the browser
  // status filter implements nsIWebProgressListener2 and
  // nsIWebProgressListener2153): add through one twin, remove through the
  // other.
  const filter = Cc[
    "@mozilla.org/appshell/component/browser-status-filter;1"
  ].createInstance(Ci.nsIWebProgress);
  webProgress.addProgressListener(
    filter.QueryInterface(Ci.nsIWebProgressListener2),
    Ci.nsIWebProgress.NOTIFY_STATUS
  );
  Assert.throws(
    () =>
      webProgress.addProgressListener(
        filter.QueryInterface(Ci.nsIWebProgressListener2153),
        Ci.nsIWebProgress.NOTIFY_STATUS
      ),
    /NS_ERROR_FAILURE/
  );
  webProgress153.removeProgressListener(
    filter.QueryInterface(Ci.nsIWebProgressListener2153)
  );
  Assert.throws(
    () =>
      webProgress.removeProgressListener(
        filter.QueryInterface(Ci.nsIWebProgressListener2)
      ),
    /NS_ERROR_FAILURE/
  );
});

add_task(function test_status_filter_store_identity() {
  const filter = Cc[
    "@mozilla.org/appshell/component/browser-status-filter;1"
  ].createInstance(Ci.nsIWebProgress);
  const filterListener = filter.QueryInterface(Ci.nsIWebProgressListener);

  const calls = [];
  const listener = newListener(calls, [
    "nsIWebProgressListener",
    "nsIWebProgressListener153",
  ]);
  filter
    .QueryInterface(Ci.nsIWebProgress153)
    .addProgressListener(
      listener.QueryInterface(Ci.nsIWebProgressListener153),
      Ci.nsIWebProgress153.NOTIFY_ALL
    );
  filterListener.onStatusChange(null, null, Cr.NS_OK, "one");
  Assert.deepEqual(calls, ["one"]);

  filter.removeProgressListener(listener);
  filterListener.onStatusChange(null, null, Cr.NS_OK, "two");
  Assert.deepEqual(calls, ["one"]);
});
