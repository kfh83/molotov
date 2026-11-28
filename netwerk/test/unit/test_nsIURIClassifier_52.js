// nsIURIClassifier and nsIURIClassifierCallback are declared as in Firefox 52.
// The later declarations live on as nsIURIClassifier153 (classify153 is its
// classify without the tracking protection flag) and
// nsIURIClassifierCallback153 (onClassifyComplete153 also gets the list,
// provider and full hash), implemented by the same URL classifier service.

"use strict";

const { UrlClassifierTestUtils } = ChromeUtils.importESModule(
  "resource://testing-common/UrlClassifierTestUtils.sys.mjs"
);

const TRACKING_TABLE = "mochitest2-track-simple";
const ANNOTATION_TABLE = "mochitest1-track-simple";

function principalFor(spec) {
  return Services.scriptSecurityManager.createContentPrincipal(
    Services.io.newURI(spec),
    {}
  );
}

add_setup(async function () {
  do_get_profile();
  await UrlClassifierTestUtils.addTestTrackers();
  registerCleanupFunction(() => UrlClassifierTestUtils.cleanupTestTrackers());
});

add_task(async function test_52_interface() {
  Assert.equal(
    Ci.nsIURIClassifier.number,
    "{596620cc-76e3-4133-9d90-360e59a794cf}"
  );
  Assert.equal(
    Ci.nsIURIClassifierCallback.number,
    "{8face46e-0c96-470f-af40-0037dcd797bd}"
  );
  Assert.notEqual(Ci.nsIURIClassifier153.number, Ci.nsIURIClassifier.number);
  Assert.notEqual(
    Ci.nsIURIClassifierCallback153.number,
    Ci.nsIURIClassifierCallback.number
  );

  let classifier = Cc["@mozilla.org/url-classifier/dbservice;1"].getService(
    Ci.nsIURIClassifier
  );
  Assert.equal(typeof classifier.classify, "function");
  Assert.equal(typeof classifier.classifyLocalWithTables, "function");
  Assert.ok(!("classify153" in classifier));
  Assert.ok(!("asyncClassifyLocalWithFeatures" in classifier));
  Assert.ok(!("getFeatureByName" in classifier));
  Assert.ok(!("getFeatureNames" in classifier));
  Assert.ok(!("sendThreatHitReport" in classifier));

  // classifyLocalWithTables: comma-separated matching tables, synchronously.
  let tables = TRACKING_TABLE + "," + ANNOTATION_TABLE;
  Assert.equal(
    classifier.classifyLocalWithTables(
      Services.io.newURI("http://tracking.example.com/"),
      tables
    ),
    TRACKING_TABLE
  );
  Assert.equal(
    classifier.classifyLocalWithTables(
      Services.io.newURI("http://itisatracker.org/"),
      tables
    ),
    TRACKING_TABLE + "," + ANNOTATION_TABLE
  );
  Assert.equal(
    classifier.classifyLocalWithTables(
      Services.io.newURI("http://example.net/"),
      tables
    ),
    ""
  );

  // classify with tracking protection reports the 52 single-argument result.
  let args = await new Promise(resolve => {
    let willClassify = classifier.classify(
      principalFor("http://tracking.example.com/"),
      true,
      (...results) => resolve(results)
    );
    Assert.ok(willClassify);
  });
  Assert.equal(args[0], Cr.NS_ERROR_TRACKING_URI);

  // The system principal is never classified.
  Assert.ok(
    !classifier.classify(
      Services.scriptSecurityManager.getSystemPrincipal(),
      true,
      () => do_throw("system principal classified")
    )
  );
});

add_task(async function test_153_interface() {
  let classifier = Cc["@mozilla.org/url-classifier/dbservice;1"]
    .getService(Ci.nsIURIClassifier)
    .QueryInterface(Ci.nsIURIClassifier153);
  Assert.ok(classifier.getFeatureNames().includes("tracking-protection"));

  let feature = classifier.getFeatureByName("tracking-protection");
  Assert.ok(feature);
  let results = await new Promise(resolve => {
    classifier.asyncClassifyLocalWithFeatures(
      Services.io.newURI("http://tracking.example.com/"),
      [feature],
      Ci.nsIUrlClassifierFeature.blocklist,
      r => resolve(r)
    );
  });
  Assert.equal(results.length, 1);
  Assert.equal(results[0].list, TRACKING_TABLE);

  Assert.ok(
    !classifier.classify153(
      Services.scriptSecurityManager.getSystemPrincipal(),
      () => do_throw("system principal classified")
    )
  );
});
