/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIApplicationReputationService and nsIApplicationReputationQuery are
// declared as in Firefox 52; later declarations live on the 153 twins. The
// service implements both and adapts 52-shaped queries.

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

function getAppRep52() {
  return Cc[
    "@mozilla.org/reputationservice/application-reputation-service;1"
  ].getService(Ci.nsIApplicationReputationService);
}

function queryReputation52(aQuery) {
  return new Promise(resolve => {
    getAppRep52().queryReputation(aQuery, (aShouldBlock, aStatus, aVerdict) =>
      resolve({ shouldBlock: aShouldBlock, status: aStatus, verdict: aVerdict })
    );
  });
}

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsIApplicationReputationService.number,
    "{c9f03479-fd68-4393-acb2-c88d4f563174}"
  );
  Assert.equal(
    Ci.nsIApplicationReputationQuery.number,
    "{812d7509-a9a3-446e-a66f-3ed8cc91ebd0}"
  );
  Assert.notEqual(
    Ci.nsIApplicationReputationService153.number,
    Ci.nsIApplicationReputationService.number
  );
  Assert.notEqual(
    Ci.nsIApplicationReputationQuery153.number,
    Ci.nsIApplicationReputationQuery.number
  );
  Assert.equal(Ci.nsIApplicationReputationService.VERDICT_DANGEROUS_HOST, 4);

  let appRep = getAppRep52();
  Assert.ok("queryReputation" in appRep);
  Assert.ok(!("isBinary" in appRep));
  Assert.ok(!("isExecutable" in appRep));
  Assert.ok(!("queryReputation153" in appRep));

  let appRep153 = appRep.QueryInterface(Ci.nsIApplicationReputationService153);
  Assert.ok(appRep153.isBinary("setup.exe"));
  Assert.ok(!appRep153.isBinary("notes.txt"));
});

add_task(async function test_query52_disabled() {
  Services.prefs.setBoolPref("browser.safebrowsing.malware.enabled", false);
  let result = await queryReputation52({
    sourceURI: NetUtil.newURI("http://example.com/file.txt"),
    referrerURI: null,
    suggestedFileName: "file.txt",
    fileSize: 12,
    sha256Hash: "",
    signatureInfo: null,
    redirects: null,
  });
  Assert.equal(result.status, Cr.NS_ERROR_NOT_AVAILABLE);
  Assert.ok(!result.shouldBlock);
  Services.prefs.clearUserPref("browser.safebrowsing.malware.enabled");
});

add_task(async function test_query52_lookup() {
  Services.prefs.setBoolPref("browser.safebrowsing.malware.enabled", true);
  Services.prefs.setBoolPref("browser.safebrowsing.downloads.enabled", true);
  Services.prefs.setCharPref(
    "urlclassifier.downloadBlockTable",
    "goog-badbinurl-shavar"
  );
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref("browser.safebrowsing.malware.enabled");
    Services.prefs.clearUserPref("browser.safebrowsing.downloads.enabled");
    Services.prefs.clearUserPref("urlclassifier.downloadBlockTable");
  });

  // 52 shape: nsIURI referrer, UTF-16 file name, nsIArray signature info.
  let result = await queryReputation52({
    sourceURI: NetUtil.newURI("http://example.com/file.txt"),
    referrerURI: NetUtil.newURI("http://example.referrer.com/page.html"),
    suggestedFileName: "f\u00efle.txt",
    fileSize: 12,
    sha256Hash: "",
    signatureInfo: Cc["@mozilla.org/array;1"].createInstance(Ci.nsIArray),
    redirects: null,
  });
  Assert.equal(result.status, Cr.NS_OK);
  Assert.ok(!result.shouldBlock);
  Assert.equal(
    result.verdict,
    Ci.nsIApplicationReputationService.VERDICT_SAFE
  );
});
