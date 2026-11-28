"use strict";

// The cache2 interfaces are declared as in Firefox 52 (nsICacheEntry,
// nsICacheEntryOpenCallback, nsICacheStorage, nsICacheStorageService,
// nsICacheStorageVisitor, nsICacheTesting); the later declarations live on the
// *153 twins, which the same objects implement.

// Reached through the 52 interfaces only, before anything (Services.cache2
// included) adds the 153 twins to the service wrapper.
const service52 = Cc["@mozilla.org/netwerk/cache-storage-service;1"].getService(
  Ci.nsICacheStorageService
);
const testing52 = service52.QueryInterface(Ci.nsICacheTesting);

function open52(storage, url, flags) {
  return new Promise(resolve => {
    storage.asyncOpenURI(Services.io.newURI(url), "", flags, {
      QueryInterface: ChromeUtils.generateQI(["nsICacheEntryOpenCallback"]),
      onCacheEntryCheck(entry, appCache) {
        Assert.equal(appCache, null);
        return Ci.nsICacheEntryOpenCallback.ENTRY_WANTED;
      },
      onCacheEntryAvailable(entry, isNew, appCache, status) {
        Assert.equal(appCache, null);
        resolve({ entry, isNew, status });
      },
    });
  });
}

function open153(storage, url, flags) {
  return new Promise(resolve => {
    storage.asyncOpenURI153(Services.io.newURI(url), "", flags, {
      QueryInterface: ChromeUtils.generateQI(["nsICacheEntryOpenCallback153"]),
      onCacheEntryCheck() {
        return Ci.nsICacheEntryOpenCallback153.ENTRY_WANTED;
      },
      onCacheEntryAvailable(entry, isNew, status) {
        resolve({ entry, isNew, status });
      },
    });
  });
}

add_task(function test_iids_and_service_shape() {
  Assert.equal(
    Ci.nsICacheEntry.number,
    "{607c2a2c-0a48-40b9-a956-8cf2bb9857cf}"
  );
  Assert.equal(
    Ci.nsICacheEntryOpenCallback.number,
    "{1fc9fe11-c6ac-4748-94bd-8555a5a12b94}"
  );
  Assert.equal(
    Ci.nsICacheStorage.number,
    "{35d104a6-d252-4fd4-8a56-3c14657cad3b}"
  );
  Assert.equal(
    Ci.nsICacheStorageService.number,
    "{ae29c44b-fbc3-4552-afaf-0a157ce771e7}"
  );
  Assert.equal(
    Ci.nsICacheStorageVisitor.number,
    "{6cc7c253-93b6-482b-8e9d-1e04d8e9d655}"
  );
  Assert.equal(
    Ci.nsICacheTesting.number,
    "{4e8ba935-92e1-4a74-944b-b1a2f02a7480}"
  );
  Assert.equal(
    Ci.nsIApplicationCache.number,
    "{06568dae-c374-4383-a122-0cc96c7177f2}"
  );
  for (let name of [
    "nsICacheEntry",
    "nsICacheEntryOpenCallback",
    "nsICacheStorage",
    "nsICacheStorageService",
    "nsICacheStorageVisitor",
    "nsICacheTesting",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }

  // 52-only constants and members; 153-only ones are absent.
  Assert.ok(!("OPEN_COMPLETE_ONLY" in Ci.nsICacheStorage));
  Assert.ok("OPEN_COMPLETE_ONLY" in Ci.nsICacheStorage153);
  Assert.ok(!("CONTENT_TYPE_IMAGE" in Ci.nsICacheEntry));
  Assert.ok("appCacheStorage" in service52);
  Assert.ok("synthesizedCacheStorage" in service52);
  Assert.ok(!("clearBaseDomain" in service52));
  Assert.ok(!("asyncVisitAllStorages" in service52));
  Assert.ok(!("diskCacheStorage153" in service52));
  Assert.ok("flush" in testing52);
  Assert.ok(!("clearDictionaryCacheMemory" in testing52));
});

add_task(async function test_52_storage_and_entry() {
  do_get_profile();

  const lci = Services.loadContextInfo.default;
  const storage = service52.memoryCacheStorage(lci);
  Assert.ok(!("asyncOpenURI153" in storage));
  Assert.ok(!("asyncOpenURIString" in storage));
  Assert.ok(!("getCacheIndexEntryAttrs" in storage));

  Assert.throws(
    () => service52.diskCacheStorage(lci),
    /Not enough arguments/,
    "52 diskCacheStorage takes aLookupAppCache"
  );
  Assert.ok(service52.diskCacheStorage(lci, true));
  Assert.throws(
    () => service52.appCacheStorage(lci, null),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  let { entry, isNew, status } = await open52(
    storage,
    "http://entry52/",
    Ci.nsICacheStorage.OPEN_NORMALLY
  );
  Assert.equal(status, Cr.NS_OK);
  Assert.ok(isNew);

  // A fresh wrapper reached through the 52 callback.
  Assert.ok(!("dismiss" in entry));
  Assert.ok(!("cacheEntryId" in entry));
  Assert.ok(!("openOutputStream153" in entry));
  Assert.ok(!("setContentType" in entry));
  for (let name of ["close", "markValid", "maybeMarkValid", "hasWriteAccess"]) {
    Assert.ok(name in entry, name);
  }

  Assert.equal(entry.predictedDataSize, 0);
  entry.predictedDataSize = 5;
  Assert.equal(entry.predictedDataSize, 5);
  Assert.ok(entry.hasWriteAccess(true));
  Assert.ok(!entry.hasWriteAccess(false));
  entry.markValid();
  entry.maybeMarkValid();
  Assert.throws(
    () => (entry.securityInfo = Services.io),
    /NS_NOINTERFACE/
  );

  entry.setMetaDataElement("meta", "52");
  entry.metaDataReady();
  let os = entry.openOutputStream(0);
  Assert.equal(os.write("hello", 5), 5);
  os.close();
  entry.close();
  Assert.equal(entry.dataSize, 5);
  Assert.equal(typeof entry.fetchCount, "number");

  // The same object answers the 153 twin.
  let entry153 = entry.QueryInterface(Ci.nsICacheEntry153);
  Assert.equal(typeof entry153.cacheEntryId, "number");
  Assert.equal(entry153.fetchCount153, entry.fetchCount);

  let read = await open52(
    storage,
    "http://entry52/",
    Ci.nsICacheStorage.OPEN_READONLY
  );
  Assert.equal(read.status, Cr.NS_OK);
  Assert.ok(!read.isNew);
  Assert.equal(read.entry.getMetaDataElement("meta"), "52");
  let is = read.entry.openInputStream(0);
  Assert.equal(NetUtil.readInputStreamToString(is, is.available()), "hello");
  is.close();

  let recreated = read.entry.recreate();
  Assert.ok(recreated);
  Assert.ok(!("dismiss" in recreated));
  recreated.QueryInterface(Ci.nsICacheEntry153).dismiss();

  // The 52 visitor gets the 52 argument list.
  await new Promise(resolve => {
    let seen = false;
    storage.asyncVisitStorage(
      {
        QueryInterface: ChromeUtils.generateQI(["nsICacheStorageVisitor"]),
        onCacheStorageInfo(entryCount) {
          Assert.ok(entryCount >= 1);
        },
        onCacheEntryInfo(uri, idEnhance, dataSize, fetchCount) {
          Assert.equal(arguments.length, 7);
          if (uri.spec == "http://entry52/") {
            seen = true;
            Assert.equal(typeof fetchCount, "number");
          }
        },
        onCacheEntryVisitCompleted() {
          Assert.ok(seen);
          resolve();
        },
      },
      true
    );
  });

  // synthesizedCacheStorage is a memory storage without size limits.
  let synthesized = service52.synthesizedCacheStorage(lci);
  let synth = await open52(
    synthesized,
    "http://synthesized52/",
    Ci.nsICacheStorage.OPEN_NORMALLY
  );
  Assert.equal(synth.status, Cr.NS_OK);
  Assert.ok(synth.isNew);
  synth.entry.QueryInterface(Ci.nsICacheEntry153).dismiss();
});

add_task(async function test_52_predicted_size_limit() {
  Services.prefs.setIntPref("browser.cache.memory.max_entry_size", 1);
  registerCleanupFunction(() =>
    Services.prefs.clearUserPref("browser.cache.memory.max_entry_size")
  );

  const storage = service52.memoryCacheStorage(
    Services.loadContextInfo.default
  );
  let { entry, status } = await open52(
    storage,
    "http://toobig52/",
    Ci.nsICacheStorage.OPEN_NORMALLY
  );
  Assert.equal(status, Cr.NS_OK);
  Assert.throws(
    () => (entry.predictedDataSize = 1024 * 1024),
    /NS_ERROR_FILE_TOO_BIG/
  );
});

add_task(async function test_153_twins() {
  const service153 = Services.cache2.QueryInterface(
    Ci.nsICacheStorageService153
  );
  const storage = service153.memoryCacheStorage153(
    Services.loadContextInfo.default
  );
  let { entry, isNew, status } = await open153(
    storage,
    "http://entry153/",
    Ci.nsICacheStorage153.OPEN_NORMALLY
  );
  Assert.equal(status, Cr.NS_OK);
  Assert.ok(isNew);
  Assert.ok(!("predictedDataSize" in entry));
  let os = entry.openOutputStream153(0, -1);
  Assert.equal(os.write("abc", 3), 3);
  os.close();
  Assert.equal(
    entry.fetchCount153,
    entry.QueryInterface(Ci.nsICacheEntry).fetchCount
  );

  const testing153 = service153.QueryInterface(Ci.nsICacheTesting153);
  testing153.clearDictionaryCacheMemory();
  await new Promise(resolve => testing153.flush(resolve));
});
