/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIStyleSheetService (preloadSheet returns the style sheet)
// beside the later nsIStyleSheetService153 (preloadSheet153 returns an opaque
// nsIPreloadedStyleSheet, preloadSheetAsync).

const SHEET = "data:text/css,p{color:red}";

add_task(async function test_52_and_153() {
  Assert.equal(
    Ci.nsIStyleSheetService.number,
    "{4de68896-e8eb-41de-8237-a797b570ac4a}"
  );
  Assert.notEqual(
    Ci.nsIStyleSheetService153.number,
    Ci.nsIStyleSheetService.number
  );
  for (let iface of [Ci.nsIStyleSheetService, Ci.nsIStyleSheetService153]) {
    Assert.equal(iface.AGENT_SHEET, 0);
    Assert.equal(iface.USER_SHEET, 1);
    Assert.equal(iface.AUTHOR_SHEET, 2);
  }

  let sss = Cc["@mozilla.org/content/style-sheet-service;1"].getService(
    Ci.nsIStyleSheetService
  );
  // A fresh 52 wrapper lacks the 153-only members.
  Assert.equal(typeof sss.preloadSheetAsync, "undefined");
  Assert.equal(typeof sss.preloadSheet153, "undefined");

  let uri = Services.io.newURI(SHEET);

  // The 52 preloadSheet returns the style sheet itself. Its declared type,
  // nsIDOMStyleSheet, can't be tested with instanceof (52 couldn't either),
  // so check the object.
  let sheet = sss.preloadSheet(uri, sss.AGENT_SHEET);
  Assert.equal(ChromeUtils.getClassName(sheet), "CSSStyleSheet");
  Assert.equal(sheet.href, SHEET);
  Assert.ok(!(sheet instanceof Ci.nsIPreloadedStyleSheet));
  Assert.throws(
    () => sss.preloadSheet(uri, 7),
    /NS_ERROR_INVALID_ARG|NS_ERROR_ILLEGAL_VALUE/
  );

  // Members both declarations share.
  Assert.ok(!sss.sheetRegistered(uri, sss.USER_SHEET));
  sss.loadAndRegisterSheet(uri, sss.USER_SHEET);
  Assert.ok(sss.sheetRegistered(uri, sss.USER_SHEET));
  sss.unregisterSheet(uri, sss.USER_SHEET);
  Assert.ok(!sss.sheetRegistered(uri, sss.USER_SHEET));

  // The same service answers the 153 twin.
  let sss153 = sss.QueryInterface(Ci.nsIStyleSheetService153);
  let preloaded = sss153.preloadSheet153(uri, sss153.AGENT_SHEET);
  Assert.ok(preloaded instanceof Ci.nsIPreloadedStyleSheet);
  let preloadedAsync = await sss153.preloadSheetAsync(
    uri,
    sss153.AUTHOR_SHEET
  );
  Assert.ok(preloadedAsync instanceof Ci.nsIPreloadedStyleSheet);
});
