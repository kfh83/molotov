/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// mozIDownloadPlatform is declared as in Firefox 52; the later declaration
// lives on mozIDownloadPlatform153, which the same object implements.

add_task(async function test_mozIDownloadPlatform_52() {
  Assert.equal(
    Ci.mozIDownloadPlatform.number,
    "{9f556e4a-d9b3-46c3-9f8f-d0db1ac6c8c1}"
  );
  Assert.notEqual(
    Ci.mozIDownloadPlatform153.number,
    Ci.mozIDownloadPlatform.number
  );
  Assert.equal(Ci.mozIDownloadPlatform.ZONE_MY_COMPUTER, 0);
  Assert.equal(Ci.mozIDownloadPlatform.ZONE_INTERNET, 3);
  Assert.equal(Ci.mozIDownloadPlatform.ZONE_RESTRICTED, 4);

  const platform = Cc[
    "@mozilla.org/toolkit/download-platform;1"
  ].createInstance(Ci.mozIDownloadPlatform);
  Assert.ok("downloadDone" in platform);
  Assert.ok("mapUrlToZone" in platform);
  Assert.ok(!("downloadDone153" in platform));
  Assert.ok(!("maybeWriteDownloadOriginInformation" in platform));

  const source = Services.io.newURI("http://example.com/file.txt");
  const target = Services.dirsvc.get("TmpD", Ci.nsIFile);
  target.append("download_platform_52.txt");

  // 52 shape: synchronous, no return value.
  Assert.strictEqual(
    platform.downloadDone(source, null, target, "text/plain", true),
    undefined
  );

  if (Services.appinfo.OS == "WINNT") {
    Assert.equal(
      platform.mapUrlToZone("file:///C:/"),
      Ci.mozIDownloadPlatform.ZONE_MY_COMPUTER
    );
  } else {
    Assert.throws(
      () => platform.mapUrlToZone("http://example.com/"),
      /NS_ERROR_NOT_IMPLEMENTED/
    );
  }

  const platform153 = platform.QueryInterface(Ci.mozIDownloadPlatform153);
  Assert.strictEqual(
    await platform153.downloadDone153(source, null, target, "text/plain", true),
    undefined
  );
  Assert.ok("maybeWriteDownloadOriginInformation" in platform153);
});
