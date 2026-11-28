/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// mozIGeckoMediaPluginService and mozIGeckoMediaPluginChromeService are
// declared as in Firefox 52; the later declarations are
// mozIGeckoMediaPluginService153 and mozIGeckoMediaPluginChromeService153.

const GMP_SERVICE_CONTRACTID = "@mozilla.org/gecko-media-plugin-service;1";

add_task(function test_iids() {
  Assert.equal(
    Ci.mozIGeckoMediaPluginService.number,
    "{44d362ae-937a-4803-bee6-f2512a0149d1}"
  );
  Assert.equal(
    Ci.mozIGeckoMediaPluginChromeService.number,
    "{32d35d21-181f-4630-8caa-a431e2ebad72}"
  );
  for (let name of [
    "mozIGeckoMediaPluginService",
    "mozIGeckoMediaPluginChromeService",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
});

add_task(function test_service() {
  do_get_profile();

  // Both interfaces reach the same object, so check the 52 wrapper before
  // anything QIs it to a later interface.
  let service = Cc[GMP_SERVICE_CONTRACTID].getService(
    Ci.mozIGeckoMediaPluginService
  );
  let chrome = Cc[GMP_SERVICE_CONTRACTID].getService(
    Ci.mozIGeckoMediaPluginChromeService
  );

  Assert.ok(!("thread153" in service), "no later thread attribute");
  Assert.ok(!("forgetThisBaseDomain" in chrome), "no forgetThisBaseDomain");
  for (let name of [
    "addPluginDirectory",
    "removePluginDirectory",
    "removeAndDeletePluginDirectory",
    "forgetThisSite",
    "isPersistentStorageAllowed",
    "getStorageDir",
  ]) {
    Assert.equal(typeof chrome[name], "function", name);
  }
  Assert.equal(typeof service.RunPluginCrashCallbacks, "function");

  // The 52 thread attribute hands out the 52 nsIThread.
  let thread = service.thread;
  Assert.ok(thread instanceof Ci.nsIThread);

  let service153 = service.QueryInterface(Ci.mozIGeckoMediaPluginService153);
  let thread153 = service153.thread153;
  Assert.ok(thread153 instanceof Ci.nsIThread153);
  // Both name the GMP thread, not the main thread.
  Assert.ok(!thread.isOnCurrentThread());
  Assert.ok(!thread153.isOnCurrentThread());

  let chrome153 = chrome.QueryInterface(
    Ci.mozIGeckoMediaPluginChromeService153
  );
  Assert.equal(typeof chrome153.forgetThisBaseDomain, "function");

  let storage = svc => {
    try {
      return svc.getStorageDir().path;
    } catch (e) {
      return e.result;
    }
  };
  Assert.equal(storage(chrome), storage(chrome153));
});
