/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The service worker interfaces come back as Firefox 52 declared them; the
// later declarations live beside them as nsIServiceWorker*153.

do_get_profile(true);

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIServiceWorkerManager.number,
    "{7404c8e8-4d47-4449-8ed1-47d1261d4e33}"
  );
  Assert.equal(
    Ci.nsIServiceWorkerInfo.number,
    "{76e357ed-208d-4e4c-9165-1c4059707879}"
  );
  Assert.equal(
    Ci.nsIServiceWorkerRegistrationInfo.number,
    "{ddbc1fd4-2f2e-4fca-a395-6e010bbedfe3}"
  );
  Assert.equal(
    Ci.nsIServiceWorkerManagerListener.number,
    "{9e523e7c-ad6f-4df0-8077-c74aebbc679d}"
  );
  for (let name of [
    "nsIServiceWorkerManager",
    "nsIServiceWorkerInfo",
    "nsIServiceWorkerRegistrationInfo",
    "nsIServiceWorkerManagerListener",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
});

add_task(function test_state_constants() {
  // 52 values.
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_INSTALLING, 0);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_INSTALLED, 1);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_ACTIVATING, 2);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_ACTIVATED, 3);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_REDUNDANT, 4);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_UNKNOWN, 5);
  Assert.equal(Ci.nsIServiceWorkerInfo.STATE_PARSED, undefined);
  Assert.equal(
    Ci.nsIServiceWorkerRegistrationInfo.UPDATE_VIA_CACHE_NONE,
    undefined
  );

  // 153 values.
  Assert.equal(Ci.nsIServiceWorkerInfo153.STATE_PARSED, 0);
  Assert.equal(Ci.nsIServiceWorkerInfo153.STATE_ACTIVATED, 4);
  Assert.equal(Ci.nsIServiceWorkerInfo153.STATE_UNKNOWN, 6);
  Assert.equal(Ci.nsIServiceWorkerRegistrationInfo153.UPDATE_VIA_CACHE_NONE, 2);
});

add_task(function test_manager_members() {
  const swm = Cc["@mozilla.org/serviceworkers/manager;1"].getService(
    Ci.nsIServiceWorkerManager
  );

  // 52-only members.
  for (let name of [
    "register",
    "getRegistrations",
    "getRegistration",
    "getReadyPromise",
    "removeReadyPromise",
    "removeAndPropagate",
    "propagateSoftUpdate",
    "shouldReportToWindow",
    "sendNotificationClickEvent",
    "sendNotificationCloseEvent",
  ]) {
    Assert.equal(typeof swm[name], "function", `52 member ${name}`);
  }

  // The manager has class info: 153 members are reachable too, and the
  // colliding ones carry the 153 suffix.
  Assert.ok(swm.QueryInterface(Ci.nsIServiceWorkerManager153));
  for (let name of [
    "registerForTest",
    "removeRegistrationsByOriginAttributes",
    "sendPushEvent153",
    "sendPushSubscriptionChangeEvent153",
  ]) {
    Assert.equal(typeof swm[name], "function", `153 member ${name}`);
  }

  // Both twins reach the same registrations.
  Assert.equal(swm.getAllRegistrations().length, 0);
  swm.removeAndPropagate("example.com");
  Assert.equal(swm.getAllRegistrations().length, 0);

  // Without a registration both push entry points fail the same way, which
  // shows each name reaches its own C++ overload.
  Assert.throws(
    () => swm.sendPushEvent("", "https://example.com/", 2, [1, 2]),
    /NS_ERROR_FAILURE/
  );
  Assert.throws(
    () => swm.sendPushEvent153("", "https://example.com/", [1, 2]),
    /NS_ERROR_FAILURE/
  );
  Assert.throws(
    () => swm.sendPushSubscriptionChangeEvent("", "https://example.com/"),
    /NS_ERROR_FAILURE/
  );
  Assert.throws(
    () => swm.propagateSoftUpdate("not an object", "https://example.com/"),
    /NS_ERROR_ILLEGAL_VALUE/
  );
  swm.propagateSoftUpdate({}, "https://example.com/");
});

add_task(function test_listener_twins() {
  const swm = Cc["@mozilla.org/serviceworkers/manager;1"].getService(
    Ci.nsIServiceWorkerManager
  );
  const listener = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIServiceWorkerManagerListener",
      "nsIServiceWorkerManagerListener153",
    ]),
    onRegister() {},
    onUnregister() {},
    onQuotaUsageCheckFinish() {},
  };
  swm.addListener(listener);
  Assert.throws(() => swm.addListener(listener), /NS_ERROR_ILLEGAL_VALUE/);
  swm.removeListener(listener);
});
