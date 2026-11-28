/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIPrefetchService is declared as in Firefox 52; the later declaration lives
// on nsIPrefetchService153, which the prefetch service implements as well.

"use strict";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIPrefetchService.number,
    "{422a1807-4e7f-463d-b8d7-ca2ceb9b5d53}"
  );
  Assert.ok(Ci.nsIPrefetchService153);
  Assert.notEqual(Ci.nsIPrefetchService153.number, Ci.nsIPrefetchService.number);
});

add_task(function test_prefetch_service() {
  // The first wrapper of the service only knows the 52 interface.
  let svc = Cc["@mozilla.org/prefetch-service;1"].getService(
    Ci.nsIPrefetchService
  );
  for (let member of ["prefetchURI", "hasMoreElements", "cancelPrefetchURI"]) {
    Assert.ok(member in svc, `nsIPrefetchService has ${member}`);
  }
  for (let member of ["prefetchURI153", "cancelPrefetchPreloadURI"]) {
    Assert.ok(!(member in svc), `nsIPrefetchService lacks ${member}`);
  }
  Assert.ok(!svc.hasMoreElements());

  // Only http(s) is prefetched; the 52 call reaches the same checks as the
  // 153 one, after its own referrer check.
  let uri = Services.io.newURI("data:text/plain,molotov");
  let referrer = Services.io.newURI("http://localhost/");
  Assert.throws(
    () => svc.prefetchURI(uri, null, null, true),
    /NS_ERROR_ILLEGAL_VALUE/
  );
  Assert.throws(
    () => svc.prefetchURI(uri, referrer, null, true),
    /NS_ERROR_ABORT/
  );
  Assert.throws(() => svc.cancelPrefetchURI(uri, null), /NS_ERROR_FAILURE/);

  let svc153 = svc.QueryInterface(Ci.nsIPrefetchService153);
  Assert.ok("prefetchURI153" in svc153);
  Assert.ok("cancelPrefetchPreloadURI" in svc153);
  let ReferrerInfo = Components.Constructor(
    "@mozilla.org/referrer-info;1",
    "nsIReferrerInfo",
    "init"
  );
  Assert.throws(
    () =>
      svc153.prefetchURI153(
        uri,
        new ReferrerInfo(Ci.nsIReferrerInfo.EMPTY, true, referrer),
        null,
        true
      ),
    /NS_ERROR_ABORT/
  );
  Assert.throws(
    () => svc153.cancelPrefetchPreloadURI(uri, null),
    /NS_ERROR_FAILURE/
  );
  Assert.ok(!svc153.hasMoreElements());
});
