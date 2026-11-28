/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52 interfaces restored across autoconfig, cookie, storage, image,
// services, libjar, tools, hal and startupcache.

"use strict";

add_task(function test_iids() {
  const iids = {
    nsICookieAcceptDialog: "{3f2f0d2c-bdea-4b5a-afc6-fcf18f66b97e}",
    nsICookiePromptService: "{65ca07c3-6241-4de1-bf41-3336470499db}",
    mozIStorageStatementParams: "{e65fe6e2-2643-463c-97e2-27665efe2386}",
    mozIStorageStatementRow: "{02eeaf95-c3db-4182-9340-222c29f68f02}",
    nsIFxAccountsUIGlue: "{ab8d0700-9577-11e3-a5e2-0800200c9a66}",
    nsISyncJPAKE: "{5ab02a98-5122-4b90-93cd-f259c4b42e3a}",
    nsIJARProtocolHandler: "{92c3b42c-98c4-11d3-8cd9-0060b0fc14a3}",
    nsIMemoryProfiler: "{1e10e7a9-bc05-4878-a687-36c9ea4428b1}",
    nsIRecoveryService: "{bc24fb33-a0c1-49ca-aa43-05f167e02fb6}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.ok(Ci[name], name);
    Assert.equal(Ci[name].number, iid, name);
  }

  // Native-only (not scriptable) in 52, so they have no Ci entry.
  for (let name of [
    "nsIAutoConfig",
    "nsIReadConfig",
    "imgIOnloadBlocker",
    "nsIProfileSaveEvent",
    "nsIStartupCache",
  ]) {
    Assert.equal(Ci[name], undefined, name);
  }
});

add_task(function test_constants() {
  Assert.equal(Ci.nsICookieAcceptDialog.ACCEPT_COOKIE, 0);
  Assert.equal(Ci.nsICookieAcceptDialog.REMEMBER_DECISION, 1);
  Assert.equal(Ci.nsICookieAcceptDialog.HOSTNAME, 2);
  Assert.equal(Ci.nsICookieAcceptDialog.COOKIESFROMHOST, 3);
  Assert.equal(Ci.nsICookieAcceptDialog.CHANGINGCOOKIE, 4);

  Assert.equal(Ci.nsICookiePromptService.DENY_COOKIE, 0);
  Assert.equal(Ci.nsICookiePromptService.ACCEPT_COOKIE, 1);
  Assert.equal(Ci.nsICookiePromptService.ACCEPT_SESSION_COOKIE, 2);

  Assert.equal(Ci.nsIRecoveryService.FOTA_UPDATE_UNKNOWN, 0);
  Assert.equal(Ci.nsIRecoveryService.FOTA_UPDATE_FAIL, 1);
  Assert.equal(Ci.nsIRecoveryService.FOTA_UPDATE_SUCCESS, 2);
});

add_task(function test_jar_protocol_handler() {
  let handler = Services.io
    .getProtocolHandler("jar")
    .QueryInterface(Ci.nsIJARProtocolHandler);
  Assert.ok(handler instanceof Ci.nsIProtocolHandler);
  let cache = handler.JARCache;
  Assert.ok(cache instanceof Ci.nsIZipReaderCache);
  Assert.equal(handler.JARCache, cache);
});

add_task(function test_storage_params_row() {
  let db = Services.storage.openSpecialDatabase("memory");
  try {
    let stmt = db.createStatement("SELECT :a AS x");
    Assert.ok(stmt.params instanceof Ci.mozIStorageStatementParams);
    stmt.params.a = 7;
    Assert.ok(stmt.executeStep());
    Assert.ok(stmt.row instanceof Ci.mozIStorageStatementRow);
    Assert.equal(stmt.row.x, 7);
    stmt.finalize();

    let astmt = db.createAsyncStatement("SELECT :a AS x");
    Assert.ok(astmt.params instanceof Ci.mozIStorageStatementParams);
    astmt.finalize();
  } finally {
    db.close();
  }
});

add_task(function test_contracts() {
  let prompt = Cc["@mozilla.org/embedcomp/cookieprompt-service;1"].getService(
    Ci.nsICookiePromptService
  );
  Assert.equal(typeof prompt.cookieDialog, "function");

  Assert.ok("@mozilla.org/autoconfiguration;1" in Cc);
  Assert.ok(Cc["@mozilla.org/autoconfiguration;1"].createInstance());
  Assert.ok("@mozilla.org/readconfig;1" in Cc);

  Assert.ok("@mozilla.org/startupcache/cache;1" in Cc);
  let sc = Cc["@mozilla.org/startupcache/cache;1"].getService();
  Assert.equal(sc, Cc["@mozilla.org/startupcache/cache;1"].getService());
});
