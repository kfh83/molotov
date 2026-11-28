/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsITransfer is declared as in Firefox 52; the later declaration lives on
// nsITransfer153, which the download transfer implements as well.

"use strict";

add_task(function test_iids() {
  Assert.equal(Ci.nsITransfer.number, "{37ec75d3-97ad-4da8-afaa-eabe5b4afd73}");
  Assert.ok(Ci.nsITransfer153);
  Assert.notEqual(Ci.nsITransfer153.number, Ci.nsITransfer.number);
  // The download classifications only exist on the 153 twin.
  Assert.equal(Ci.nsITransfer.DOWNLOAD_ACCEPTABLE, undefined);
  Assert.equal(Ci.nsITransfer153.DOWNLOAD_ACCEPTABLE, 0);
  Assert.equal(Ci.nsITransfer153.DOWNLOAD_FORBIDDEN, 1);
  Assert.equal(Ci.nsITransfer153.DOWNLOAD_POTENTIALLY_UNSAFE, 2);
});

function newTransfer() {
  return Cc["@mozilla.org/transfer;1"].createInstance(Ci.nsITransfer);
}

add_task(function test_transfer_implements_both() {
  let transfer = newTransfer();
  Assert.equal(transfer.QueryInterface(Ci.nsITransfer153), transfer);
  Assert.equal(transfer.QueryInterface(Ci.nsIWebProgressListener2), transfer);
  // 52 init takes eight arguments, the 153 one twelve.
  Assert.equal(transfer.init.length, 8);
  Assert.equal(transfer.init153.length, 12);
  Assert.equal(typeof transfer.setSignatureInfo, "function");
  Assert.equal(typeof transfer.setSignatureInfo153, "function");
});

add_task(async function test_52_init() {
  let source = Services.io.newURI("http://localhost/molotov52.txt");
  let targetFile = do_get_tempdir();
  targetFile.append("molotov52.txt");
  let target = Services.io.newFileURI(targetFile);
  let cancelable = {
    QueryInterface: ChromeUtils.generateQI(["nsICancelable"]),
    cancel() {},
  };

  let transfer = newTransfer();
  transfer.init(
    source,
    target,
    "",
    null,
    Date.now() * 1000,
    null,
    cancelable,
    false
  );
  let download = await transfer.downloadPromise;
  Assert.equal(download.source.url, source.spec);
  Assert.ok(!download.source.isPrivate);
  Assert.equal(download.target.path, targetFile.path);
  await download.finalize(true);
});

add_task(function test_signature_info() {
  let transfer = newTransfer();
  // 52 hands over an nsIArray of certificate lists.
  transfer.setSignatureInfo(
    Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray)
  );
  Assert.deepEqual(transfer._signatureInfo, []);
  transfer.setSignatureInfo153([[[1, 2, 3]]]);
  Assert.deepEqual(transfer._signatureInfo, [[[1, 2, 3]]]);
});
