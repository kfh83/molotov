/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIExternalHelperAppService, nsPIExternalAppLauncher, nsIHelperAppLauncher
// and nsIHelperAppLauncherDialog are declared as in Firefox 52; the later
// declarations live on the 153 twins, which the same objects implement.

"use strict";

const { MockRegistrar } = ChromeUtils.importESModule(
  "resource://testing-common/MockRegistrar.sys.mjs"
);
const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

const TEST_TYPE = "application/x-molotov-test52";

add_setup(function () {
  do_get_profile();
  Services.prefs.setBoolPref(
    "browser.download.always_ask_before_handling_new_types",
    true
  );
  Services.prefs.setBoolPref("browser.download.enable_spam_prevention", false);
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref(
      "browser.download.always_ask_before_handling_new_types"
    );
    Services.prefs.clearUserPref("browser.download.enable_spam_prevention");
  });
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIExternalHelperAppService.number,
    "{1e4f3ae1-b737-431f-a95d-31fa8da70199}"
  );
  Assert.equal(
    Ci.nsPIExternalAppLauncher.number,
    "{6613e2e7-feab-4e3a-bb1f-b03200d544ec}"
  );
  Assert.equal(
    Ci.nsIHelperAppLauncher.number,
    "{acf2a516-7d7f-4771-8b22-6c4a559c088e}"
  );
  Assert.equal(
    Ci.nsIHelperAppLauncherDialog.number,
    "{bfc739f3-8d75-4034-a6f8-1039a5996bad}"
  );
  for (let name of [
    "nsIExternalHelperAppService",
    "nsPIExternalAppLauncher",
    "nsIHelperAppLauncher",
    "nsIHelperAppLauncherDialog",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
  Assert.equal(Ci.nsIHelperAppLauncherDialog.REASON_CANTHANDLE, 0);
  Assert.equal(Ci.nsIHelperAppLauncherDialog.REASON_SERVERREQUEST, 1);
  Assert.equal(Ci.nsIHelperAppLauncherDialog.REASON_TYPESNIFFED, 2);
});

function newDataChannel() {
  return NetUtil.newChannel({
    uri: `data:${TEST_TYPE},molotov`,
    loadUsingSystemPrincipal: true,
  });
}

add_task(function test_service() {
  // The first wrapper of the service only knows the 52 interfaces.
  let svc = Cc["@mozilla.org/uriloader/external-helper-app-service;1"].getService(
    Ci.nsIExternalHelperAppService
  );
  Assert.ok("doContent" in svc);
  Assert.ok("applyDecodingForExtension" in svc);
  for (let member of [
    "doContent153",
    "createListener",
    "getPreferredDownloadsDirectory",
  ]) {
    Assert.ok(!(member in svc), `nsIExternalHelperAppService lacks ${member}`);
  }
  Assert.ok(!svc.applyDecodingForExtension("gz", "application/x-gzip"));
  Assert.ok(svc.applyDecodingForExtension("txt", "application/x-gzip"));

  let launcher = svc.QueryInterface(Ci.nsPIExternalAppLauncher);
  Assert.ok("deleteTemporaryFileOnExit" in launcher);
  Assert.ok("deleteTemporaryPrivateFileWhenPossible" in launcher);
  Assert.ok(!("deletePrivateFileWhenPossible" in launcher));

  // 52 doContent takes any request; it must be a channel.
  let request = {
    QueryInterface: ChromeUtils.generateQI(["nsIRequest"]),
  };
  Assert.throws(
    () => svc.doContent(TEST_TYPE, request, null, true),
    /NS_ERROR_ILLEGAL_VALUE/
  );

  let svc153 = svc.QueryInterface(Ci.nsIExternalHelperAppService153);
  Assert.ok("doContent153" in svc153);
  Assert.ok("createListener" in svc153);
  let dir = svc153.getPreferredDownloadsDirectory();
  Assert.ok(dir instanceof Ci.nsIFile);
  Assert.ok(
    "deletePrivateFileWhenPossible" in
      svc.QueryInterface(Ci.nsPIExternalAppLauncher153)
  );
});

add_task(function test_launcher_from_52_doContent() {
  let svc = Cc["@mozilla.org/uriloader/external-helper-app-service;1"].getService(
    Ci.nsIExternalHelperAppService
  );
  let listener = svc.doContent(TEST_TYPE, newDataChannel(), null, true);
  Assert.ok(listener instanceof Ci.nsIStreamListener);
  Assert.ok(listener instanceof Ci.nsIHelperAppLauncher);
  for (let member of [
    "saveToDisk",
    "launchWithApplication",
    "saveDestinationAvailable",
    "setWebProgressListener",
    "MIMEInfo",
    "suggestedFileName",
  ]) {
    Assert.ok(member in listener, `nsIHelperAppLauncher has ${member}`);
  }
  for (let member of [
    "promptForSaveDestination",
    "setDownloadToLaunch",
    "launchLocalFile",
    "saveDestinationAvailable153",
    "browsingContextId",
  ]) {
    Assert.ok(!(member in listener), `nsIHelperAppLauncher lacks ${member}`);
  }
  Assert.equal(listener.MIMEInfo.MIMEType, TEST_TYPE);

  let launcher153 = listener.QueryInterface(Ci.nsIHelperAppLauncher153);
  for (let member of [
    "promptForSaveDestination",
    "setDownloadToLaunch",
    "launchLocalFile",
    "saveDestinationAvailable153",
  ]) {
    Assert.ok(member in launcher153, `nsIHelperAppLauncher153 has ${member}`);
  }
  Assert.equal(launcher153.browsingContextId, 0);
  Assert.ok(launcher153 instanceof Ci.nsICancelable);
  launcher153.cancel(Cr.NS_BINDING_ABORTED);
});

// Starts a download of TEST_TYPE through the 153 entry point and resolves
// with the arguments the registered dialog's show() received.
function showDialogFor(dialog) {
  let { promise, resolve } = Promise.withResolvers();
  dialog.show = (...args) => resolve(args);
  let cid = MockRegistrar.register(
    "@mozilla.org/helperapplauncherdialog;1",
    dialog
  );
  let channel = newDataChannel();
  let svc = Cc["@mozilla.org/uriloader/external-helper-app-service;1"].getService(
    Ci.nsIExternalHelperAppService153
  );
  let listener = svc.doContent153(TEST_TYPE, channel, null, false);
  channel
    .QueryInterface(Ci.nsIChannel153)
    .asyncOpen153(listener.QueryInterface(Ci.nsIStreamListener153));
  return promise.finally(() => MockRegistrar.unregister(cid));
}

add_task(async function test_native_calls_52_dialog() {
  // A dialog written for 52 only implements nsIHelperAppLauncherDialog.
  let [launcher, context, reason] = await showDialogFor({
    QueryInterface: ChromeUtils.generateQI(["nsIHelperAppLauncherDialog"]),
  });
  Assert.ok("saveToDisk" in launcher, "the dialog gets the 52 launcher");
  Assert.ok(!("promptForSaveDestination" in launcher));
  Assert.equal(context, null);
  Assert.equal(reason, Ci.nsIHelperAppLauncherDialog.REASON_CANTHANDLE);
  // The 52 callback cancels the download when no file was chosen.
  launcher.saveDestinationAvailable(null);
});

add_task(async function test_native_calls_153_dialog() {
  let [launcher, context, reason] = await showDialogFor({
    QueryInterface: ChromeUtils.generateQI(["nsIHelperAppLauncherDialog153"]),
  });
  Assert.ok("promptForSaveDestination" in launcher);
  Assert.ok(!("saveToDisk" in launcher), "the dialog gets the 153 launcher");
  Assert.equal(context, null);
  Assert.equal(reason, Ci.nsIHelperAppLauncherDialog153.REASON_CANTHANDLE);
  launcher.saveDestinationAvailable153(null);
});

add_task(function test_dialog_implements_both() {
  let dialog = Cc["@mozilla.org/helperapplauncherdialog;1"].createInstance(
    Ci.nsIHelperAppLauncherDialog
  );
  Assert.equal(dialog.QueryInterface(Ci.nsIHelperAppLauncherDialog153), dialog);
  Assert.equal(typeof dialog.show, "function");
  Assert.equal(typeof dialog.promptForSaveToFileAsync, "function");
});
