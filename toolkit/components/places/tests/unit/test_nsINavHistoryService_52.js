/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's history interfaces (nsINavHistoryService, nsINavHistoryResult,
// the result nodes, nsINavHistoryQuery, nsINavHistoryQueryOptions and
// nsINavHistoryResultObserver) beside their 153 twins, and 52's
// nsINavHistoryObserver, nsINavHistoryBatchCallback and
// nsINavHistoryResultTreeViewer.

const IIDS_52 = {
  nsINavHistoryResultNode: "{91d104bb-17ef-404b-9f9a-d9ed8de6824c}",
  nsINavHistoryContainerResultNode: "{3e9cc95f-0d93-45f1-894f-908eeb9866d7}",
  nsINavHistoryQueryResultNode: "{62817759-4fee-44a3-b58c-3e2f5afc9d0a}",
  nsINavHistoryResultObserver: "{f62d8b6b-3c4e-4a9f-a897-db605d0b7a0f}",
  nsINavHistoryResult: "{c2229ce3-2159-4001-859c-7013c52f7619}",
  nsINavHistoryQuery: "{dc87ae79-22f1-4dcf-975b-852b01d210cb}",
  nsINavHistoryQueryOptions: "{8198dfa7-8061-4766-95cb-fa86b3c00a47}",
  nsINavHistoryService: "{8a1f527e-c9d7-4a51-bf0c-d86f0379b701}",
};

const REMOVED_IIDS_52 = {
  nsINavHistoryResultTreeViewer: "{f8b518c0-1faf-11df-8a39-0800200c9a66}",
  nsINavHistoryObserver: "{0f0f45b0-13a1-44ae-a0ab-c6046ec6d4da}",
  nsINavHistoryBatchCallback: "{5a5a9154-95ac-4e3d-90df-558816297407}",
};

function service52() {
  return Cc["@mozilla.org/browser/nav-history-service;1"].getService(
    Ci.nsINavHistoryService
  );
}

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} keeps its 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 has its own IID`);
  }
  for (let [name, iid] of Object.entries(REMOVED_IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} is back with its 52 IID`);
  }
});

add_task(function test_constants() {
  let options = Ci.nsINavHistoryQueryOptions;
  Assert.equal(options.SORT_BY_KEYWORD_ASCENDING, 9);
  Assert.equal(options.SORT_BY_ANNOTATION_DESCENDING, 20);
  Assert.equal(options.RESULTS_AS_FULL_VISIT, 2);
  Assert.equal(options.RESULTS_AS_TAG_QUERY, 6);
  Assert.equal(options.QUERY_TYPE_UNIFIED, 2);
  // 153-only constants live on the twin.
  Assert.equal(options.RESULTS_AS_ROOTS_QUERY, undefined);
  Assert.equal(Ci.nsINavHistoryQueryOptions153.RESULTS_AS_ROOTS_QUERY, 8);
  Assert.equal(Ci.nsINavHistoryService.TRANSITION_TYPED, 2);
  Assert.equal(Ci.nsINavHistoryService.DATABASE_SCHEMA_VERSION, undefined);
  Assert.greater(Ci.nsINavHistoryService153.DATABASE_SCHEMA_VERSION, 0);
  Assert.equal(Ci.nsINavHistoryResultNode.RESULT_TYPE_FOLDER, 6);
  Assert.equal(Ci.nsINavHistoryObserver.ATTRIBUTE_FAVICON, 3);
  Assert.equal(Ci.nsINavHistoryResultTreeViewer.INDEX_INVISIBLE, 0xffffffff);
});

add_task(async function test_service() {
  let hs = service52();
  Assert.ok(hs instanceof Ci.nsINavHistoryService153);
  Assert.equal(typeof hs.makeGuid, "function", "153 members stay reachable");

  let uri = Services.io.newURI("http://example.com/fifty-two/");
  Assert.equal(hs.getPageTitle(uri), null, "unknown pages have a void title");

  let notifications = [];
  let observer = {
    QueryInterface: ChromeUtils.generateQI(["nsINavHistoryObserver"]),
    onBeginUpdateBatch() {
      notifications.push("begin");
    },
    onEndUpdateBatch() {
      notifications.push("end");
    },
    onVisit(aURI, aVisitId, aTime, aSessionId, aReferrerId, aTransition) {
      notifications.push(["visit", aURI.spec, aTransition]);
    },
    onTitleChanged(aURI, aTitle) {
      notifications.push(["title", aURI.spec, aTitle]);
    },
    onFrecencyChanged() {},
    onManyFrecenciesChanged() {},
    onDeleteURI(aURI) {
      notifications.push(["delete", aURI.spec]);
    },
    onClearHistory() {
      notifications.push("clear");
    },
    onPageChanged() {},
    onDeleteVisits() {},
  };
  hs.addObserver(observer, false);
  Assert.equal(hs.getObservers({}).length, 1);

  await PlacesTestUtils.addVisits({
    uri,
    title: "Fifty-two",
    transition: Ci.nsINavHistoryService.TRANSITION_TYPED,
  });
  Assert.ok(hs.hasHistoryEntries);
  Assert.equal(hs.getPageTitle(uri), "Fifty-two");
  await TestUtils.waitForCondition(
    () => notifications.some(n => n[0] == "visit"),
    "52 history observers hear about visits"
  );
  Assert.deepEqual(
    notifications.find(n => n[0] == "visit"),
    ["visit", uri.spec, Ci.nsINavHistoryService.TRANSITION_TYPED]
  );

  notifications = [];
  hs.runInBatchMode(() => notifications.push("batched"), null);
  Assert.deepEqual(notifications, ["begin", "batched", "end"]);

  notifications = [];
  await PlacesUtils.history.remove(uri);
  await TestUtils.waitForCondition(
    () => notifications.some(n => n[0] == "delete"),
    "52 history observers hear about removals"
  );

  hs.removeObserver(observer);
  Assert.equal(hs.getObservers({}).length, 0);
  hs.clearEmbedVisits();
  await PlacesUtils.history.clear();
});

add_task(async function test_query_and_options() {
  let hs = service52();
  let menuId = await PlacesTestUtils.promiseItemId(
    PlacesUtils.bookmarks.menuGuid
  );

  let query = hs.getNewQuery();
  Assert.ok(query instanceof Ci.nsINavHistoryQuery);
  Assert.ok(query instanceof Ci.nsINavHistoryQuery153);

  // 52 array members take and return counts.
  query.setTransitions([Ci.nsINavHistoryService.TRANSITION_TYPED], 1);
  Assert.equal(query.transitionCount, 1);
  Assert.deepEqual(query.getTransitions({}), [2]);
  Assert.deepEqual(query.getTransitions153(), [2]);

  query.setFolders([menuId], 1);
  Assert.equal(query.folderCount, 1);
  Assert.deepEqual(query.getFolders({}), [menuId]);
  Assert.deepEqual(query.getParents(), [PlacesUtils.bookmarks.menuGuid]);

  query.onlyBookmarked = true;
  Assert.ok(query.onlyBookmarked);
  query.annotation = "fifty/two";
  Assert.ok(query.hasAnnotation);
  query.annotationIsNot = true;

  let clone = query.clone();
  Assert.deepEqual(clone.getFolders({}), [menuId]);
  Assert.ok(clone.onlyBookmarked);
  Assert.equal(clone.annotation, "fifty/two");

  let options = hs.getNewQueryOptions();
  Assert.ok(options instanceof Ci.nsINavHistoryQueryOptions153);
  options.sortingMode = options.SORT_BY_ANNOTATION_ASCENDING;
  options.sortingAnnotation = "fifty/two";
  options.excludeReadOnlyFolders = true;
  Assert.equal(options.sortingAnnotation, "fifty/two");
  Assert.ok(options.excludeReadOnlyFolders);
  options.resultType = options.RESULTS_AS_TAG_CONTENTS;
  Assert.equal(options.queryType, options.QUERY_TYPE_BOOKMARKS);
  options.resultType = options.RESULTS_AS_URI;

  let string = hs.queriesToQueryString([query], 1, options);
  Assert.ok(string.includes("onlyBookmarked=1"), string);
  Assert.ok(string.includes("!annotation=fifty%2Ftwo"), string);
  Assert.ok(string.includes("sortingAnnotation=fifty%2Ftwo"), string);
  Assert.ok(string.includes("excludeReadOnlyFolders=1"), string);

  // 52 query strings: folder ids and root names, several ORed queries.
  let queries = {};
  let count = {};
  let parsedOptions = {};
  hs.queryStringToQueries(
    `place:folder=BOOKMARKS_MENU&OR&folder=${menuId}&onlyBookmarked=1&sort=1`,
    queries,
    count,
    parsedOptions
  );
  Assert.equal(count.value, 2);
  Assert.deepEqual(queries.value[0].getFolders({}), [menuId]);
  Assert.deepEqual(queries.value[1].getFolders({}), [menuId]);
  Assert.ok(queries.value[1].onlyBookmarked);
  Assert.equal(parsedOptions.value.sortingMode, 1);

  hs.queryStringToQueries("place:", queries, count, parsedOptions);
  Assert.equal(count.value, 0, "an empty query string has no queries");
});

add_task(async function test_result_and_nodes() {
  let hs = service52();
  let bm = await PlacesUtils.bookmarks.insert({
    parentGuid: PlacesUtils.bookmarks.menuGuid,
    url: "http://example.com/bookmark52/",
    title: "Bookmark 52",
  });
  let menuId = await PlacesTestUtils.promiseItemId(
    PlacesUtils.bookmarks.menuGuid
  );

  let query = hs.getNewQuery();
  query.setFolders([menuId], 1);
  let options = hs.getNewQueryOptions();
  let result = hs.executeQueries([query], 1, options);
  Assert.ok(result instanceof Ci.nsINavHistoryResult);
  Assert.ok(result instanceof Ci.nsINavHistoryResult153);
  Assert.throws(
    () => hs.executeQueries([query, query], 2, options),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  let events = [];
  let observer = {
    QueryInterface: ChromeUtils.generateQI(["nsINavHistoryResultObserver"]),
    result: null,
    containerStateChanged(aNode, aOldState, aNewState) {
      events.push(["state", aNewState]);
    },
    nodeInserted() {},
    nodeRemoved() {},
    nodeMoved() {},
    nodeTitleChanged(aNode, aTitle) {
      events.push(["title", aTitle]);
    },
    nodeURIChanged(aNode, aNewURI) {
      events.push(["uri", aNewURI]);
    },
    nodeIconChanged() {},
    nodeHistoryDetailsChanged() {},
    nodeTagsChanged() {},
    nodeKeywordChanged() {},
    nodeAnnotationChanged() {},
    nodeDateAddedChanged() {},
    nodeLastModifiedChanged() {},
    invalidateContainer() {},
    sortingChanged() {},
    batching() {},
  };
  result.addObserver(observer, false);
  Assert.ok(observer.result, "the result hands itself to 52 observers");

  let root = result.root;
  Assert.ok(root instanceof Ci.nsINavHistoryQueryResultNode);
  root.containerOpen = true;
  Assert.deepEqual(events[0], [
    "state",
    Ci.nsINavHistoryContainerResultNode.STATE_OPENED,
  ]);

  // 52 query node members.
  let rootQueries = root.getQueries({});
  Assert.equal(rootQueries.length, 1);
  Assert.ok(rootQueries[0] instanceof Ci.nsINavHistoryQuery);
  Assert.equal(root.folderItemId, menuId);

  let child = root.getChild(root.childCount - 1);
  Assert.equal(child.uri, bm.url.href);
  Assert.equal(child.fromVisitId, -1);
  Assert.ok(
    root.findNodeByDetails(child.uri, child.time, child.itemId, false) == child,
    "findNodeByDetails finds the child"
  );
  Assert.equal(root.findNodeByDetails("http://nope/", 0, -1, true), null);
  Assert.equal(root.getChildIndex(child), root.childCount - 1);

  // 52 observers get the new URI.
  await PlacesUtils.bookmarks.update({
    guid: bm.guid,
    url: "http://example.com/bookmark52-moved/",
  });
  await TestUtils.waitForCondition(
    () => events.some(e => e[0] == "uri"),
    "52 result observers hear about URI changes"
  );
  Assert.deepEqual(
    events.find(e => e[0] == "uri"),
    ["uri", "http://example.com/bookmark52-moved/"]
  );

  result.sortingAnnotation = "fifty/two";
  Assert.equal(result.sortingAnnotation, "fifty/two");

  result.removeObserver(observer);
  root.containerOpen = false;
  await PlacesUtils.bookmarks.eraseEverything();
});

add_task(async function test_visit_nodes() {
  let hs = service52();
  let uri = Services.io.newURI("http://example.com/visit52/");
  await PlacesTestUtils.addVisits([{ uri }, { uri }]);

  let query = hs.getNewQuery();
  query.uri = uri;
  let options = hs.getNewQueryOptions();
  options.resultType = options.RESULTS_AS_FULL_VISIT;
  let root = hs.executeQuery(query, options).root;
  root.containerOpen = true;
  Assert.equal(root.childCount, 2);
  let node = root.getChild(0);
  Assert.greater(node.visitId, 0);
  Assert.equal(typeof node.fromVisitId, "number");
  root.containerOpen = false;
  await PlacesUtils.history.clear();
});
