/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/
 */

// nsIApplicationUpdateService is declared as in Firefox 52; the later
// declaration lives on nsIApplicationUpdateService153 (checkForBackgroundUpdates153,
// selectUpdate153, downloadUpdate153), which UpdateService also implements.

add_task(async function test_iids_and_constants() {
  setupTestCommon();
  Assert.equal(
    Ci.nsIApplicationUpdateService.number,
    "{1107d207-a263-403a-b268-05772ec10757}"
  );
  Assert.equal(
    Ci.nsIApplicationUpdateService153.number,
    "{f4d3cb3d-9d1b-48d9-a689-9bcd8610458a}"
  );
  Assert.equal(Ci.nsIApplicationUpdateService.STATE_IDLE, undefined);
  Assert.equal(Ci.nsIApplicationUpdateService.DOWNLOAD_SUCCESS, undefined);
  Assert.equal(Ci.nsIApplicationUpdateService153.STATE_IDLE, 1);
  Assert.equal(Ci.nsIApplicationUpdateService153.DOWNLOAD_SUCCESS, 1);
});

add_task(async function test_52_members() {
  let aus = Cc["@mozilla.org/updates/update-service;1"].getService(
    Ci.nsIApplicationUpdateService
  );
  Assert.ok(aus.QueryInterface(Ci.nsIApplicationUpdateService153));
  for (let name of [
    "checkForBackgroundUpdates153",
    "selectUpdate153",
    "downloadUpdate153",
    "applyOsUpdate",
    "getUpdatesDirectory",
    "pauseDownload",
  ]) {
    Assert.equal(typeof aus[name], "function", name);
  }

  Assert.ok(aus.backgroundChecker.QueryInterface(Ci.nsIUpdateChecker));
  Assert.ok(aus.getUpdatesDirectory() instanceof Ci.nsIFile);
  Assert.equal(!!aus.isDownloading, false);
  Assert.equal(aus.selectUpdate([], 0), null);
  Assert.throws(() => aus.applyOsUpdate(null), /NS_ERROR_NOT_IMPLEMENTED/);
  // NS_ERROR_NULL_POINTER shares its value with (and is reported as)
  // NS_ERROR_ILLEGAL_VALUE.
  Assert.throws(
    () => aus.downloadUpdate(null, true),
    e => e.result == Cr.NS_ERROR_NULL_POINTER
  );
  aus.pauseDownload();
  Assert.equal(typeof aus.canCheckForUpdates, "boolean");

  await doTestFinish();
});
