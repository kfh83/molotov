/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// mozIAsyncHistory and mozIVisitInfoCallback are declared as in Firefox 52;
// the later declarations are mozIAsyncHistory153 and mozIVisitInfoCallback153,
// which History implements too.

const TEST_URL = "http://mozias52.example.com/";
const MISSING_GUID = "aaaaaaaaaaaa";

function getHistory() {
  return Cc["@mozilla.org/browser/history;1"].getService(Ci.mozIAsyncHistory);
}

function visit(url) {
  return {
    uri: Services.io.newURI(url),
    visits: [
      {
        transitionType: Ci.nsINavHistoryService.TRANSITION_LINK,
        visitDate: PlacesUtils.toPRTime(new Date()),
      },
    ],
  };
}

add_task(function test_iids() {
  Assert.equal(
    Ci.mozIAsyncHistory.number,
    "{1643efd2-a329-4733-a39d-17069c8d3b2d}"
  );
  Assert.equal(
    Ci.mozIVisitInfoCallback.number,
    "{1f266877-2859-418b-a11b-ec3ae4f4f93d}"
  );
  Assert.notEqual(Ci.mozIAsyncHistory153.number, Ci.mozIAsyncHistory.number);
  Assert.notEqual(
    Ci.mozIVisitInfoCallback153.number,
    Ci.mozIVisitInfoCallback.number
  );
});

add_task(function test_both_twins() {
  let history = getHistory();
  Assert.ok(history instanceof Ci.mozIAsyncHistory);
  Assert.ok(history instanceof Ci.mozIAsyncHistory153);
  // 52 members.
  Assert.equal(typeof history.getPlacesInfo, "function");
  Assert.equal(typeof history.updatePlaces, "function");
  Assert.equal(typeof history.isURIVisited, "function");
  // 153 members, renamed where they collide with 52 ones.
  Assert.equal(typeof history.updatePlaces153, "function");
  Assert.equal(typeof history.clearCache, "function");
});

add_task(async function test_updatePlaces_52_callback() {
  let history = getHistory();
  let results = [];
  let completionArgs = await new Promise(resolve => {
    // A 52 callback: no QueryInterface, no ignoreResults/ignoreErrors.
    history.updatePlaces(visit(TEST_URL), {
      handleResult(placeInfo) {
        results.push(placeInfo);
      },
      handleError(resultCode) {
        do_throw(`updatePlaces failed: ${resultCode}`);
      },
      handleCompletion(...args) {
        resolve(args);
      },
    });
  });
  Assert.equal(results.length, 1);
  Assert.equal(results[0].uri.spec, TEST_URL);
  Assert.equal(completionArgs.length, 0, "52 handleCompletion has no args");
});

add_task(async function test_updatePlaces153_callback() {
  let history = getHistory();
  let updated = await new Promise(resolve => {
    history.updatePlaces153(visit(TEST_URL + "153"), {
      ignoreResults: true,
      ignoreErrors: true,
      handleResult() {
        do_throw("ignoreResults is set");
      },
      handleError() {
        do_throw("ignoreErrors is set");
      },
      handleCompletion(updatedCount) {
        resolve(updatedCount);
      },
    });
  });
  Assert.equal(updated, 1);
});

add_task(async function test_getPlacesInfo() {
  let history = getHistory();
  let pageInfo = await PlacesUtils.history.fetch(TEST_URL);
  Assert.ok(pageInfo, "The page was added");

  let results = [];
  let errors = [];
  let completionArgs = await new Promise(resolve => {
    history.getPlacesInfo(
      [Services.io.newURI(TEST_URL), pageInfo.guid, MISSING_GUID],
      {
        handleResult(placeInfo) {
          results.push(placeInfo);
        },
        handleError(resultCode, placeInfo) {
          errors.push({ resultCode, placeInfo });
        },
        handleCompletion(...args) {
          resolve(args);
        },
      }
    );
  });
  Assert.equal(results.length, 2);
  for (let placeInfo of results) {
    Assert.equal(placeInfo.uri.spec, TEST_URL);
    Assert.equal(placeInfo.guid, pageInfo.guid);
    Assert.equal(placeInfo.visits, null);
  }
  Assert.equal(errors.length, 1);
  Assert.equal(errors[0].resultCode, Cr.NS_ERROR_NOT_AVAILABLE);
  Assert.equal(errors[0].placeInfo.guid, MISSING_GUID);
  Assert.equal(completionArgs.length, 0);

  Assert.throws(
    () => history.getPlacesInfo("not a guid", { handleCompletion() {} }),
    /NS_ERROR_ILLEGAL_VALUE/
  );
});

add_task(async function test_getPlacesInfo_153_callback() {
  // A callback that also implements the 153 twin is called through it.
  let history = getHistory();
  let completionArgs = await new Promise(resolve => {
    history.getPlacesInfo([Services.io.newURI(TEST_URL)], {
      QueryInterface: ChromeUtils.generateQI([
        "mozIVisitInfoCallback",
        "mozIVisitInfoCallback153",
      ]),
      ignoreResults: false,
      ignoreErrors: false,
      handleResult() {},
      handleError() {},
      handleCompletion(...args) {
        resolve(args);
      },
    });
  });
  Assert.deepEqual(completionArgs, [0]);
});
