/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The loader family (nsIStreamLoader, nsIIncrementalStreamLoader,
// nsIIncrementalStreamLoaderObserver, nsIIncrementalDownload,
// nsIDownloadObserver, nsIBackgroundFileSaver) is declared as in Firefox 52;
// the later declarations live on the 153 twins the same objects implement.

"use strict";

function makeRequest() {
  return {
    name: "test-request",
    QueryInterface: ChromeUtils.generateQI(["nsIRequest"]),
  };
}

function makeStream(data) {
  const stream = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream153
  );
  stream.setByteStringData(data);
  return stream;
}

function makeContext() {
  const ctx = {};
  ctx.wrappedJSObject = ctx;
  return ctx;
}

function bytes(data, length) {
  return String.fromCharCode.apply(null, data.slice(0, length));
}

add_task(function test_stream_loader_52() {
  Assert.equal(
    Ci.nsIStreamLoader.number,
    "{323bcff1-7513-4e1f-a541-1c9213c2ed1b}"
  );
  Assert.notEqual(Ci.nsIStreamLoader153.number, Ci.nsIStreamLoader.number);

  const loader = Cc["@mozilla.org/network/stream-loader;1"].createInstance(
    Ci.nsIStreamLoader
  );
  Assert.ok(!("init153" in loader));
  Assert.ok(!("onStartRequest153" in loader));
  Assert.ok(!("onDataFinished" in loader));
  Assert.ok("onStartRequest" in loader);

  const ctx = makeContext();
  const events = [];
  let completed = null;
  loader.init(
    {
      onStreamComplete(aLoader, aCtxt, aStatus, aLength, aData) {
        completed = { ctxt: aCtxt, status: aStatus, data: bytes(aData, aLength) };
      },
      QueryInterface: ChromeUtils.generateQI(["nsIStreamLoaderObserver"]),
    },
    {
      onStartRequest(aRequest, aCtxt) {
        events.push(["start", aCtxt.wrappedJSObject]);
      },
      onStopRequest(aRequest, aCtxt, aStatus) {
        events.push(["stop", aCtxt.wrappedJSObject, aStatus]);
      },
      QueryInterface: ChromeUtils.generateQI(["nsIRequestObserver"]),
    }
  );

  const request = makeRequest();
  loader.onStartRequest(request, ctx);
  loader.onDataAvailable(request, ctx, makeStream("hello"), 0, 5);
  Assert.equal(loader.numBytesRead, 5);
  loader.onStopRequest(request, ctx, Cr.NS_OK);

  Assert.equal(completed.ctxt.wrappedJSObject, ctx);
  Assert.equal(completed.status, Cr.NS_OK);
  Assert.equal(completed.data, "hello");
  Assert.deepEqual(events, [
    ["start", ctx],
    ["stop", ctx, Cr.NS_OK],
  ]);
});

add_task(function test_stream_loader_153() {
  const loader = Cc["@mozilla.org/network/stream-loader;1"]
    .createInstance(Ci.nsIStreamLoader)
    .QueryInterface(Ci.nsIStreamLoader153);

  const events = [];
  let completed = null;
  loader.init153(
    {
      onStreamComplete(aLoader, aCtxt, aStatus, aLength, aData) {
        completed = { ctxt: aCtxt, data: bytes(aData, aLength) };
      },
      QueryInterface: ChromeUtils.generateQI(["nsIStreamLoaderObserver"]),
    },
    {
      onStartRequest153() {
        events.push("start");
      },
      onStopRequest153(aRequest, aStatus) {
        events.push("stop:" + aStatus);
      },
      QueryInterface: ChromeUtils.generateQI(["nsIRequestObserver153"]),
    }
  );

  const request = makeRequest();
  loader.onStartRequest153(request);
  loader.onDataAvailable153(request, makeStream("world"), 0, 5);
  loader.onStopRequest153(request, Cr.NS_OK);

  Assert.equal(completed.ctxt, null);
  Assert.equal(completed.data, "world");
  Assert.deepEqual(events, ["start", "stop:" + Cr.NS_OK]);
});

add_task(function test_incremental_stream_loader() {
  Assert.equal(
    Ci.nsIIncrementalStreamLoader.number,
    "{a023b060-ba23-431a-b449-2dd63e220554}"
  );
  Assert.equal(
    Ci.nsIIncrementalStreamLoaderObserver.number,
    "{07c3d2cc-5454-4618-9f4f-cd93de9504a4}"
  );
  Assert.notEqual(
    Ci.nsIIncrementalStreamLoader153.number,
    Ci.nsIIncrementalStreamLoader.number
  );
  Assert.notEqual(
    Ci.nsIIncrementalStreamLoaderObserver153.number,
    Ci.nsIIncrementalStreamLoaderObserver.number
  );

  const contractID = "@mozilla.org/network/incremental-stream-loader;1";
  const loader = Cc[contractID].createInstance(Ci.nsIIncrementalStreamLoader);
  Assert.ok(!("onStartRequest153" in loader));
  Assert.ok(!("onDataFinished" in loader));

  // A 52 observer has no onStartRequest and gets the asyncOpen context.
  const ctx = makeContext();
  let incremental = null;
  let completed = null;
  loader.init({
    onIncrementalData(aLoader, aCtxt, aLength, aData, aConsumed) {
      incremental = { ctxt: aCtxt.wrappedJSObject, data: bytes(aData, aLength) };
      aConsumed.value = 0;
    },
    onStreamComplete(aLoader, aCtxt, aStatus, aLength, aData) {
      completed = { ctxt: aCtxt.wrappedJSObject, data: bytes(aData, aLength) };
    },
    QueryInterface: ChromeUtils.generateQI([
      "nsIIncrementalStreamLoaderObserver",
    ]),
  });
  const request = makeRequest();
  loader.onStartRequest(request, ctx);
  loader.onDataAvailable(request, ctx, makeStream("abc"), 0, 3);
  loader.onStopRequest(request, ctx, Cr.NS_OK);
  Assert.equal(incremental.ctxt, ctx);
  Assert.equal(incremental.data, "abc");
  Assert.equal(completed.ctxt, ctx);
  Assert.equal(completed.data, "abc");

  // A 153 observer also sees onStartRequest.
  const loader153 = Cc[contractID]
    .createInstance(Ci.nsIIncrementalStreamLoader)
    .QueryInterface(Ci.nsIIncrementalStreamLoader153);
  let started = false;
  let data153 = null;
  loader153.init({
    onStartRequest() {
      started = true;
    },
    onIncrementalData(aLoader, aCtxt, aLength, aData, aConsumed) {
      aConsumed.value = 0;
    },
    onStreamComplete(aLoader, aCtxt, aStatus, aLength, aData) {
      data153 = bytes(aData, aLength);
    },
    QueryInterface: ChromeUtils.generateQI([
      "nsIIncrementalStreamLoaderObserver",
      "nsIIncrementalStreamLoaderObserver153",
    ]),
  });
  loader153.onStartRequest153(request);
  loader153.onDataAvailable153(request, makeStream("xyz"), 0, 3);
  loader153.onStopRequest153(request, Cr.NS_OK);
  Assert.ok(started);
  Assert.equal(data153, "xyz");
});

add_task(function test_incremental_download() {
  Assert.equal(
    Ci.nsIIncrementalDownload.number,
    "{6687823f-56c4-461d-93a1-7f6cb7dfbfba}"
  );
  Assert.notEqual(
    Ci.nsIIncrementalDownload153.number,
    Ci.nsIIncrementalDownload.number
  );

  const contractID = "@mozilla.org/network/incremental-download;1";
  const uri = Services.io.newURI("http://localhost/file.bin");
  const dest = do_get_tempdir();
  dest.append("incremental_52.part");

  const download = Cc[contractID].createInstance(Ci.nsIIncrementalDownload);
  Assert.ok(!("init153" in download));
  Assert.ok(!("start153" in download));
  Assert.ok(!("cancelWithReason" in download));
  download.init(uri, dest, -1, -1);
  Assert.ok(download.URI.equals(uri));
  Assert.equal(download.destination.path, dest.path);
  Assert.throws(
    () => download.init(uri, dest, -1, -1),
    /NS_ERROR_ALREADY_INITIALIZED/
  );

  const download153 = Cc[contractID]
    .createInstance(Ci.nsIIncrementalDownload)
    .QueryInterface(Ci.nsIIncrementalDownload153);
  download153.init153(uri, dest, -1, -1, "X-Test: 1\r\n");
  Assert.ok(download153.finalURI.equals(uri));
});

add_task(function test_download_observer() {
  Assert.equal(
    Ci.nsIDownloadObserver.number,
    "{44b3153e-a54e-4077-a527-b0325e40924e}"
  );
  Assert.notEqual(
    Ci.nsIDownloadObserver153.number,
    Ci.nsIDownloadObserver.number
  );

  const request = makeRequest();
  const ctx = makeContext();

  // A 52 observer receives the context.
  let result52 = null;
  const file52 = do_get_tempdir();
  file52.append("downloader_52.tmp");
  const downloader = Cc["@mozilla.org/network/downloader;1"].createInstance(
    Ci.nsIDownloader
  );
  downloader.init(
    {
      onDownloadComplete(aDownloader, aRequest, aCtxt, aStatus, aFile) {
        result52 = { ctxt: aCtxt.wrappedJSObject, status: aStatus, aFile };
      },
      QueryInterface: ChromeUtils.generateQI(["nsIDownloadObserver"]),
    },
    file52
  );
  downloader.onStartRequest(request, ctx);
  downloader.onStopRequest(request, ctx, Cr.NS_OK);
  Assert.equal(result52.ctxt, ctx);
  Assert.equal(result52.status, Cr.NS_OK);
  Assert.equal(result52.aFile.path, file52.path);
  file52.remove(false);

  // An observer with both twins is called through the 153 one.
  let result153 = null;
  const file153 = do_get_tempdir();
  file153.append("downloader_153.tmp");
  const downloader153 = Cc[
    "@mozilla.org/network/downloader;1"
  ].createInstance(Ci.nsIDownloader);
  downloader153.init(
    {
      onDownloadComplete() {
        do_throw("52 onDownloadComplete called on a 153 observer");
      },
      onDownloadComplete153(aDownloader, aRequest, aStatus, aFile) {
        result153 = { status: aStatus, aFile };
      },
      QueryInterface: ChromeUtils.generateQI([
        "nsIDownloadObserver",
        "nsIDownloadObserver153",
      ]),
    },
    file153
  );
  const listener153 = downloader153.QueryInterface(Ci.nsIStreamListener153);
  listener153.onStartRequest153(request);
  listener153.onStopRequest153(request, Cr.NS_OK);
  Assert.equal(result153.status, Cr.NS_OK);
  Assert.equal(result153.aFile.path, file153.path);
  file153.remove(false);
});

add_task(async function test_background_file_saver() {
  do_get_profile();
  Assert.equal(
    Ci.nsIBackgroundFileSaver.number,
    "{c43544a4-682c-4262-b407-2453d26e660d}"
  );
  Assert.notEqual(
    Ci.nsIBackgroundFileSaver153.number,
    Ci.nsIBackgroundFileSaver.number
  );

  const saver = Cc[
    "@mozilla.org/network/background-file-saver;1?mode=outputstream"
  ].createInstance(Ci.nsIBackgroundFileSaver);
  Assert.ok(!("signatureInfo153" in saver));
  Assert.ok("signatureInfo" in saver);

  const target = do_get_tempdir();
  target.append("saver_52.bin");
  const complete = new Promise((resolve, reject) => {
    saver.observer = {
      onTargetChange() {},
      onSaveComplete(aSaver, aStatus) {
        if (Components.isSuccessCode(aStatus)) {
          resolve();
        } else {
          reject(new Components.Exception("Saver failed.", aStatus));
        }
      },
    };
  });

  Assert.throws(() => saver.signatureInfo, /NS_ERROR_NOT_AVAILABLE/);
  saver.enableSignatureInfo();
  saver.setTarget(target, false);
  const data = "unsigned data";
  saver.QueryInterface(Ci.nsIOutputStream).write(data, data.length);
  saver.finish(Cr.NS_OK);
  await complete;

  // 52 shape: an nsIArray (of nsIArray of nsIX509Cert); unsigned data has none.
  const sigInfo = saver.signatureInfo;
  Assert.ok(sigInfo instanceof Ci.nsIArray);
  Assert.equal(sigInfo.length, 0);

  // 153 shape: Array<Array<Array<uint8_t>>>.
  const sigInfo153 = saver.QueryInterface(
    Ci.nsIBackgroundFileSaver153
  ).signatureInfo153;
  Assert.ok(Array.isArray(sigInfo153));
  Assert.equal(sigInfo153.length, 0);

  target.remove(false);
});
