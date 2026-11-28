/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIDownloadHistory (@mozilla.org/browser/download-history;1) is answered by
// the places History service. nsIGlobalHistory2 had no implementation.

const SOURCE_URL = "http://downloadhistory52.example.com/file.zip";
const REFERRER_URL = "http://downloadhistory52.example.com/";
const DEST_URL = "file:///tmp/file.zip";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIDownloadHistory.number,
    "{4dcd6a12-a091-4f38-8360-022929635746}"
  );
  Assert.equal(
    Ci.nsIGlobalHistory2.number,
    "{cf777d42-1270-4b34-be7b-2931c93feda5}"
  );
  Assert.ok(!("@mozilla.org/browser/global-history;2" in Cc));
});

add_task(async function test_addDownload() {
  let dh = Cc["@mozilla.org/browser/download-history;1"].getService(
    Ci.nsIDownloadHistory
  );
  Assert.ok(
    Cc["@mozilla.org/browser/history;1"]
      .getService(Ci.mozIAsyncHistory)
      .QueryInterface(Ci.nsIDownloadHistory)
  );

  let visited = PlacesTestUtils.waitForNotification("page-visited", events =>
    events.some(e => e.url == SOURCE_URL)
  );
  let startTime = PlacesUtils.toPRTime(new Date(2016, 0, 1));
  dh.addDownload(
    Services.io.newURI(SOURCE_URL),
    Services.io.newURI(REFERRER_URL),
    startTime,
    Services.io.newURI(DEST_URL)
  );
  await visited;
  await PlacesTestUtils.promiseAsyncUpdates();

  let info = await PlacesUtils.history.fetch(SOURCE_URL, {
    includeVisits: true,
    includeAnnotations: true,
  });
  Assert.ok(info);
  Assert.equal(info.visits.length, 1);
  Assert.equal(
    info.visits[0].transition,
    PlacesUtils.history.TRANSITIONS.DOWNLOAD
  );
  Assert.equal(PlacesUtils.toPRTime(info.visits[0].date), startTime);
  Assert.equal(
    info.annotations.get("downloads/destinationFileURI"),
    DEST_URL
  );

  dh.removeAllDownloads();
  await PlacesTestUtils.promiseAsyncUpdates();
  info = await PlacesUtils.history.fetch(SOURCE_URL, { includeVisits: true });
  Assert.ok(!info || !info.visits.length);
});
