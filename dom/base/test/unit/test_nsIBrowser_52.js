/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIBrowser, nsIBrowserDOMWindow and nsIOpenURIInFrameParams
// beside their later 153 twins.

add_task(function test_nsIBrowser() {
  Assert.equal(
    Ci.nsIBrowser.number,
    "{14e5a0cb-e223-4202-95e8-fe53275193ea}"
  );
  Assert.notEqual(Ci.nsIBrowser153.number, Ci.nsIBrowser.number);

  let received = null;
  let impl = {
    relatedBrowser: null,
    dropLinks(count, links) {
      received = [count, links];
    },
    dropLinks153(links, principal) {
      received = [links, principal];
    },
    swapBrowsers() {},
    closeBrowser() {},
    QueryInterface: ChromeUtils.generateQI(["nsIBrowser", "nsIBrowser153"]),
  };
  let browser52 = impl.QueryInterface(Ci.nsIBrowser);
  Assert.ok(browser52.QueryInterface(Ci.nsIBrowser153));
  browser52.dropLinks(3, ["https://example.com/", "", ""]);
  Assert.deepEqual(received, [3, ["https://example.com/", "", ""]]);
});

add_task(function test_nsIBrowserDOMWindow() {
  Assert.equal(
    Ci.nsIBrowserDOMWindow.number,
    "{9d17f3dd-672b-451e-afd2-b1115df780d5}"
  );
  Assert.notEqual(
    Ci.nsIBrowserDOMWindow153.number,
    "{2a9bb880-5d73-40f3-8152-c60c8d137a14}"
  );
  Assert.equal(Ci.nsIBrowserDOMWindow.OPEN_SWITCHTAB, 4);
  Assert.equal(Ci.nsIBrowserDOMWindow153.OPEN_PRINT_BROWSER, 4);
  for (let name of [
    "OPEN_PRINT_BROWSER",
    "OPEN_NEWTAB_BACKGROUND",
    "OPEN_NEWTAB_FOREGROUND",
    "OPEN_NEWTAB_AFTER_CURRENT",
    "OPEN_NO_REFERRER",
  ]) {
    Assert.ok(!(name in Ci.nsIBrowserDOMWindow), name + " is 153-only");
    Assert.ok(name in Ci.nsIBrowserDOMWindow153, name + " is on the twin");
  }
  Assert.ok(!("OPEN_SWITCHTAB" in Ci.nsIBrowserDOMWindow153));
});

add_task(function test_nsIOpenURIInFrameParams() {
  Assert.equal(
    Ci.nsIOpenURIInFrameParams.number,
    "{e774db14-79ac-4156-a7a3-aa3fd0a22c10}"
  );
  Assert.notEqual(
    Ci.nsIOpenURIInFrameParams153.number,
    Ci.nsIOpenURIInFrameParams.number
  );
});
