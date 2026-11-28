// The URL classifier interfaces are declared as in Firefox 52. The later
// declarations live on as nsIUrlClassifierDBService153,
// nsIUrlClassifierLookupCallback153, nsIUrlClassifierHashCompleter153,
// nsIUrlClassifierHashCompleterCallback153, nsIUrlClassifierPrefixSet153,
// nsIUrlClassifierStreamUpdater153, nsIUrlClassifierUtils153 and
// nsIUrlListManager153, implemented by the same objects.

"use strict";

add_task(function test_52_iids() {
  const iids = {
    nsIUrlClassifierDBService: "{7a258022-6765-11e5-b379-b37b1f2354be}",
    nsIUrlClassifierHashCompleter: "{231fb2ad-ea8a-4e63-a331-eafc3b434811}",
    nsIUrlClassifierHashCompleterCallback:
      "{da16de40-df26-414d-bde7-c4faf4504868}",
    nsIUrlClassifierPrefixSet: "{3d8579f0-75fa-4e00-ba41-38661d5b5d17}",
    nsIUrlClassifierStreamUpdater: "{e1797597-f4d6-4dd3-a1e1-745ad352cd80}",
    nsIUrlClassifierUtils: "{e4f0e59c-b922-48b0-a7b6-1735c1f96fed}",
    nsIUrlListManager: "{d60a08ee-5c83-4eb6-bdfb-79fd0716501e}",
    nsIUrlListManagerCallback: "{fa4caf12-d057-4e7e-81e9-ce066ceee90b}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
    if (name != "nsIUrlListManagerCallback") {
      Assert.ok(Ci[name + "153"], name + "153");
      Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
    }
  }
});

add_task(function test_prefixset_52() {
  let pset = Cc["@mozilla.org/url-classifier/prefixset;1"].createInstance(
    Ci.nsIUrlClassifierPrefixSet
  );
  Assert.equal(typeof pset.loadFromFile, "function");
  Assert.equal(typeof pset.storeToFile, "function");
  pset.init("test52");
  let prefixes = [1, 5, 100, 70000];
  pset.setPrefixes(prefixes, prefixes.length);

  let file = do_get_profile().clone();
  file.append("test52.pset");
  pset.storeToFile(file);

  let loaded = Cc["@mozilla.org/url-classifier/prefixset;1"].createInstance(
    Ci.nsIUrlClassifierPrefixSet
  );
  loaded.init("test52-loaded");
  loaded.loadFromFile(file);
  Assert.deepEqual(loaded.getPrefixes({}), prefixes);
  Assert.ok(loaded.contains(100));
  Assert.ok(!loaded.contains(101));

  Assert.ok(loaded.QueryInterface(Ci.nsIUrlClassifierPrefixSet153));
  Assert.ok(!loaded.isEmpty());
});

add_task(function test_utils_52() {
  let utils = Cc["@mozilla.org/url-classifier/utils;1"].getService(
    Ci.nsIUrlClassifierUtils
  );
  Assert.ok(!("getTelemetryProvider" in utils));
  Assert.ok(!("makeUpdateRequestV4153" in utils));
  // The provider comes from the browser.safebrowsing.provider.*.lists prefs;
  // the -proto lists are also claimed by the later google5 provider, so use
  // a list only one provider names.
  Assert.equal(utils.getProvider("goog-phish-shavar"), "google");

  let names = ["goog-phish-proto", "goog-malware-proto"];
  let states = ["", ""];
  let request52 = utils.makeUpdateRequestV4(names, states, names.length);

  let utils153 = utils.QueryInterface(Ci.nsIUrlClassifierUtils153);
  Assert.equal(utils153.makeUpdateRequestV4153(names, states), request52);
});

add_task(function test_dbservice_52() {
  let dbservice = Cc["@mozilla.org/url-classifier/dbservice;1"].getService(
    Ci.nsIUrlClassifierDBService
  );
  Assert.equal(typeof dbservice.setLastUpdateTime, "function");
  Assert.throws(
    () => dbservice.setLastUpdateTime("test-phish-simple", Date.now()),
    /NS_ERROR_NOT_IMPLEMENTED/
  );
  Assert.ok(dbservice.QueryInterface(Ci.nsIUrlClassifierDBService153));
});

add_task(function test_stream_updater_52() {
  let updater = Cc["@mozilla.org/url-classifier/streamupdater;1"].getService(
    Ci.nsIUrlClassifierStreamUpdater
  );
  Assert.ok(updater.QueryInterface(Ci.nsIUrlClassifierStreamUpdater153));
});

add_task(function test_js_components_52() {
  let completer = Cc["@mozilla.org/url-classifier/hashcompleter;1"].getService(
    Ci.nsIUrlClassifierHashCompleter
  );
  Assert.ok(completer.QueryInterface(Ci.nsIUrlClassifierHashCompleter153));
  Assert.throws(
    () =>
      completer.complete("abcd", "", {
        completion() {},
        completionFinished() {},
      }),
    /NS_ERROR_NOT_INITIALIZED/
  );

  let listManager = Cc["@mozilla.org/url-classifier/listmanager;1"].getService(
    Ci.nsIUrlListManager
  );
  Assert.ok(listManager.QueryInterface(Ci.nsIUrlListManager153));
  Assert.equal(typeof listManager.safeLookup, "function");
});
