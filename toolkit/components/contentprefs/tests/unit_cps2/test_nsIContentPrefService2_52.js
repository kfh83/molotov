/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIContentPrefService2 and nsIContentPref beside the later
// 153 twins.

add_task(async function test_iids() {
  Assert.equal(
    Ci.nsIContentPrefService2.number,
    "{bed98666-d995-470f-bebd-62476d318576}"
  );
  Assert.equal(
    Ci.nsIContentPref.number,
    "{9f24948d-24b5-4b1b-b554-7dbd58c1d792}"
  );
  Assert.notEqual(
    Ci.nsIContentPrefService2153.number,
    Ci.nsIContentPrefService2.number
  );
  Assert.notEqual(Ci.nsIContentPref153.number, Ci.nsIContentPref.number);
  Assert.ok(!("GROUP_NAME_MAX_LENGTH" in Ci.nsIContentPrefService2));
  Assert.equal(Ci.nsIContentPrefService2153.GROUP_NAME_MAX_LENGTH, 2000);
});

add_task(async function test_getCached_both_shapes() {
  await reset();
  await set("a.com", "foo", 1);
  let svc = Cc["@mozilla.org/content-pref/service;1"].getService(
    Ci.nsIContentPrefService2
  );
  Assert.ok(svc.QueryInterface(Ci.nsIContentPrefService2153));

  let len = {};
  let prefs52 = svc.getCachedBySubdomainAndName("a.com", "foo", null, len);
  Assert.equal(prefs52.length, 1);
  Assert.equal(prefs52[0].value, 1);
  Assert.ok(prefs52[0] instanceof Ci.nsIContentPref);
  Assert.ok(prefs52[0] instanceof Ci.nsIContentPref153);

  let prefs153 = svc.getCachedBySubdomainAndName153("a.com", "foo", null);
  Assert.equal(prefs153.length, 1);
  Assert.equal(prefs153[0].domain, "a.com");
  await reset();
});
