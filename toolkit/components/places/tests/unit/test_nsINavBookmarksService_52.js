/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsINavBookmarksService, nsINavBookmarkObserver and nsITaggingService are
// declared as in Firefox 52; the later declarations live on
// nsINavBookmarksService153 and nsITaggingService153, which the same objects
// implement.

const systemPrincipal = Services.scriptSecurityManager.getSystemPrincipal();

// Wrappers created in a fresh compartment only know the interfaces they were
// reached through, so the 153 members must be absent there.
function getService52(contractID, iface) {
  const sandbox = Cu.Sandbox(systemPrincipal, {
    wantComponents: true,
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `Components.classes["${contractID}"]
       .getService(Components.interfaces.${iface})`,
    sandbox,
    undefined,
    "resource://gre/modules/test_nsINavBookmarksService_52.js"
  );
}

add_task(async function test_interfaces() {
  Assert.equal(
    Ci.nsINavBookmarksService.number,
    "{24533891-afa6-4663-b72d-3143d03f1b04}"
  );
  Assert.equal(
    Ci.nsINavBookmarkObserver.number,
    "{c06b4e7d-15b1-4d4f-bdf7-147d2be9084a}"
  );
  Assert.equal(
    Ci.nsITaggingService.number,
    "{9759bd0e-78e2-4421-9ed1-c676e1af3513}"
  );
  Assert.notEqual(
    Ci.nsINavBookmarksService153.number,
    Ci.nsINavBookmarksService.number
  );
  Assert.notEqual(Ci.nsITaggingService153.number, Ci.nsITaggingService.number);

  const bs = getService52(
    "@mozilla.org/browser/nav-bookmarks-service;1",
    "nsINavBookmarksService"
  );
  Assert.ok(!("totalSyncChanges" in bs));
  Assert.ok(!("SYNC_STATUS_NORMAL" in bs));
  Assert.ok("moveItem" in bs);
  Assert.ok("runInBatchMode" in bs);
  Assert.ok("bookmarksMenuFolder" in bs);
  Assert.equal(bs.SOURCE_IMPORT_REPLACE, 3);
  Assert.equal(
    typeof bs.QueryInterface(Ci.nsINavBookmarksService153).totalSyncChanges,
    "number"
  );

  const ts = getService52(
    "@mozilla.org/browser/tagging-service;1",
    "nsITaggingService"
  );
  Assert.ok(!("getTagsForURI153" in ts));
  Assert.ok("getURIsForTag" in ts);
  Assert.ok("allTags" in ts);
  Assert.equal(ts.MAX_TAG_LENGTH, 100);
  Assert.ok("getTagsForURI153" in ts.QueryInterface(Ci.nsITaggingService153));
});

add_task(async function test_bookmarks_52() {
  const bs = Cc["@mozilla.org/browser/nav-bookmarks-service;1"].getService(
    Ci.nsINavBookmarksService
  );

  const menu = bs.bookmarksMenuFolder;
  Assert.equal(
    menu,
    await PlacesTestUtils.promiseItemId(PlacesUtils.bookmarks.menuGuid)
  );
  Assert.equal(
    bs.toolbarFolder,
    await PlacesTestUtils.promiseItemId(PlacesUtils.bookmarks.toolbarGuid)
  );
  Assert.equal(bs.getFolderIdForItem(menu), bs.placesRoot);

  const notifications = [];
  const observer = {
    skipTags: false,
    skipDescendantsOnItemRemoval: false,
    onBeginUpdateBatch() {
      notifications.push(["begin"]);
    },
    onEndUpdateBatch() {
      notifications.push(["end"]);
    },
    onItemAdded(id, parentId, index, type, uri, title) {
      notifications.push(["added", id, parentId, index, type, title]);
    },
    onItemRemoved(id, parentId, index, type) {
      notifications.push(["removed", id, parentId, index, type]);
    },
    onItemChanged(id, property, isAnno, newValue) {
      notifications.push(["changed", id, property, newValue]);
    },
    onItemVisited() {},
    onItemMoved(id, oldParentId, oldIndex, newParentId, newIndex) {
      notifications.push([
        "moved",
        id,
        oldParentId,
        oldIndex,
        newParentId,
        newIndex,
      ]);
    },
    QueryInterface: ChromeUtils.generateQI(["nsINavBookmarkObserver"]),
  };
  bs.addObserver(observer, false);
  Assert.equal(bs.getObservers().length, 1);

  const uri = Services.io.newURI("http://example.com/52");
  const folderId = bs.createFolder(menu, "52 folder", bs.DEFAULT_INDEX);
  const bmId = bs.insertBookmark(folderId, uri, bs.DEFAULT_INDEX, "52 page");
  const sepId = bs.insertSeparator(folderId, bs.DEFAULT_INDEX);
  Assert.deepEqual(notifications.splice(0), [
    [
      "added",
      folderId,
      menu,
      bs.getItemIndex(folderId),
      bs.TYPE_FOLDER,
      "52 folder",
    ],
    ["added", bmId, folderId, 0, bs.TYPE_BOOKMARK, "52 page"],
    ["added", sepId, folderId, 1, bs.TYPE_SEPARATOR, null],
  ]);

  Assert.equal(bs.getItemType(bmId), bs.TYPE_BOOKMARK);
  Assert.equal(bs.getItemType(sepId), bs.TYPE_SEPARATOR);
  Assert.equal(bs.getFolderIdForItem(bmId), folderId);
  Assert.equal(bs.getIdForItemAt(folderId, 0), bmId);
  Assert.equal(bs.getIdForItemAt(folderId, bs.DEFAULT_INDEX), sepId);
  Assert.equal(bs.getBookmarkURI(bmId).spec, uri.spec);
  Assert.ok(bs.isBookmarked(uri));
  Assert.equal(bs.getBookmarkedURIFor(uri).spec, uri.spec);
  Assert.deepEqual(bs.getBookmarkIdsForURI(uri), [bmId]);

  bs.moveItem(sepId, folderId, 0);
  Assert.equal(bs.getItemIndex(sepId), 0);
  Assert.equal(bs.getItemIndex(bmId), 1);
  Assert.deepEqual(notifications.splice(0), [
    ["moved", sepId, folderId, 1, folderId, 0],
  ]);

  bs.setItemTitle(bmId, "renamed");
  Assert.equal(bs.getItemTitle(bmId), "renamed");
  Assert.deepEqual(notifications.splice(0), [
    ["changed", bmId, "title", "renamed"],
  ]);

  const dateAdded = PlacesUtils.toPRTime(new Date(2017, 0, 1));
  bs.setItemDateAdded(bmId, dateAdded);
  Assert.equal(bs.getItemDateAdded(bmId), dateAdded);
  Assert.equal(bs.getItemLastModified(bmId), dateAdded);
  Assert.ok(
    notifications
      .splice(0)
      .some(n => n[2] == "dateAdded" && n[3] == String(dateAdded))
  );

  bs.setKeywordForBookmark(bmId, "Kw52");
  Assert.equal(bs.getKeywordForBookmark(bmId), "kw52");
  Assert.equal(bs.getURIForKeyword("kw52").spec, uri.spec);
  Assert.deepEqual(notifications.splice(0), [
    ["changed", bmId, "keyword", "kw52"],
  ]);

  const uri2 = Services.io.newURI("http://example.org/52");
  bs.changeBookmarkURI(bmId, uri2);
  Assert.equal(bs.getBookmarkURI(bmId).spec, uri2.spec);
  Assert.deepEqual(notifications.splice(0), [
    ["changed", bmId, "uri", uri2.spec],
  ]);

  // The 153 API sees the changes made through the 52 API.
  const fetched = await PlacesUtils.bookmarks.fetch({ url: uri2 });
  Assert.equal(fetched.title, "renamed");
  Assert.equal(fetched.index, 1);

  let batchData = null;
  const userData = { value: 52 };
  userData.wrappedJSObject = userData;
  bs.runInBatchMode(data => {
    batchData = data;
  }, userData);
  Assert.equal(batchData.wrappedJSObject, userData);
  Assert.deepEqual(notifications.splice(0), [["begin"], ["end"]]);

  const subFolderId = bs.createFolder(folderId, "52 subfolder", 0);
  notifications.splice(0);
  const txn = bs.getRemoveFolderTransaction(subFolderId);
  txn.doTransaction();
  Assert.equal(bs.getItemIndex(subFolderId), -1);
  txn.undoTransaction();
  Assert.equal(bs.getItemTitle(subFolderId), "52 subfolder");
  Assert.equal(bs.getFolderIdForItem(subFolderId), folderId);
  Assert.equal(bs.getItemIndex(subFolderId), 0);
  notifications.splice(0);

  bs.removeFolderChildren(folderId);
  Assert.equal(bs.getIdForItemAt(folderId, 0), -1);
  Assert.ok(notifications.splice(0).every(n => n[0] == "removed"));

  const folderIndex = bs.getItemIndex(folderId);
  bs.removeItem(folderId);
  Assert.deepEqual(notifications.splice(0), [
    ["removed", folderId, menu, folderIndex, bs.TYPE_FOLDER],
  ]);

  bs.removeObserver(observer);
  bs.insertSeparator(menu, bs.DEFAULT_INDEX);
  Assert.equal(notifications.length, 0);

  await PlacesUtils.bookmarks.eraseEverything();
});

add_task(async function test_tagging_52() {
  const ts = Cc["@mozilla.org/browser/tagging-service;1"].getService(
    Ci.nsITaggingService
  );
  const uri = Services.io.newURI("http://example.com/tagged52");
  await PlacesUtils.bookmarks.insert({
    parentGuid: PlacesUtils.bookmarks.unfiledGuid,
    url: uri,
  });

  ts.tagURI(uri, ["tag52", "other52"]);
  Assert.deepEqual(ts.getTagsForURI(uri), ["other52", "tag52"]);
  const count = {};
  Assert.deepEqual(ts.getTagsForURI(uri, count), ["other52", "tag52"]);
  Assert.equal(count.value, 2);
  Assert.ok(ts.hasTags);
  Assert.ok(ts.allTags.includes("tag52"));
  Assert.deepEqual(
    ts.getURIsForTag("tag52").map(u => u.spec),
    [uri.spec]
  );
  Assert.deepEqual(ts.getURIsForTag("missing52"), []);
  Assert.deepEqual(PlacesUtils.tagging.getTagsForURI153(uri), [
    "other52",
    "tag52",
  ]);

  ts.untagURI(uri, null);
  Assert.deepEqual(ts.getTagsForURI(uri), []);

  await PlacesUtils.bookmarks.eraseEverything();
});
