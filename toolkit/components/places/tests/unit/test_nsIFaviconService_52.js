/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIFaviconService is declared as in Firefox 52; the later declaration is
// nsIFaviconService153, which the favicon service implements too.

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIFaviconService.number,
    "{e81e0b0c-b9f1-4c2e-8f3c-b809933cf73c}"
  );
  Assert.notEqual(Ci.nsIFaviconService153.number, Ci.nsIFaviconService.number);

  Assert.equal(Ci.nsIFaviconService.MAX_FAVICON_BUFFER_SIZE, 10240);
  Assert.equal(Ci.nsIFaviconService.FAVICON_LOAD_PRIVATE, 1);
  Assert.equal(Ci.nsIFaviconService.FAVICON_LOAD_NON_PRIVATE, 2);
  Assert.ok(!("ICONDATA_FLAGS_RICH" in Ci.nsIFaviconService));

  Assert.equal(Ci.nsIFaviconService153.MAX_FAVICON_BUFFER_SIZE, 65536);
  Assert.equal(Ci.nsIFaviconService153.ICONDATA_FLAGS_RICH, 1);
});

add_task(function test_both_twins() {
  let favicons = Cc["@mozilla.org/browser/favicon-service;1"].getService(
    Ci.nsIFaviconService
  );
  Assert.ok(favicons instanceof Ci.nsIFaviconService);
  Assert.ok(favicons instanceof Ci.nsIFaviconService153);
  // 52-only members.
  for (let name of [
    "addFailedFavicon",
    "removeFailedFavicon",
    "isFailedFavicon",
  ]) {
    Assert.equal(typeof favicons[name], "function", name);
  }
  // 153 members.
  for (let name of [
    "setFaviconForPage",
    "getFaviconForPage",
    "tryCopyFavicons",
    "preferredSizeFromURI",
  ]) {
    Assert.equal(typeof favicons[name], "function", name);
  }
  Assert.equal(
    favicons.defaultFavicon.spec,
    "chrome://global/skin/icons/defaultFavicon.svg"
  );
});

add_task(function test_failed_favicon_cache() {
  let favicons = Cc["@mozilla.org/browser/favicon-service;1"].getService(
    Ci.nsIFaviconService
  );
  let iconURI = Services.io.newURI("http://failed.example.com/favicon.ico");
  let otherURI = Services.io.newURI("http://other.example.com/favicon.ico");

  Assert.ok(!favicons.isFailedFavicon(iconURI));
  favicons.addFailedFavicon(iconURI);
  Assert.ok(favicons.isFailedFavicon(iconURI));
  Assert.ok(!favicons.isFailedFavicon(otherURI));

  // Removing an icon that is not in the cache silently succeeds.
  favicons.removeFailedFavicon(otherURI);
  favicons.removeFailedFavicon(iconURI);
  Assert.ok(!favicons.isFailedFavicon(iconURI));

  Assert.throws(() => favicons.addFailedFavicon(null), /NS_ERROR_ILLEGAL_VALUE/);

  // The cache keeps at most 256 entries, dropping the oldest first.
  for (let i = 0; i < 300; i++) {
    favicons.addFailedFavicon(
      Services.io.newURI(`http://failed${i}.example.com/favicon.ico`)
    );
  }
  Assert.ok(
    !favicons.isFailedFavicon(
      Services.io.newURI("http://failed0.example.com/favicon.ico")
    )
  );
  Assert.ok(
    favicons.isFailedFavicon(
      Services.io.newURI("http://failed299.example.com/favicon.ico")
    )
  );
});
