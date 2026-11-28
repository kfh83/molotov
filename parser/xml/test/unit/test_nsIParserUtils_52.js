/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIParserUtils and nsIExpatSink are declared as in Firefox 52; later
// additions live on the 153 twins.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIParserUtils.number,
    "{a1101145-0025-411e-8873-fdf57bf28128}"
  );
  Assert.equal(Ci.nsIExpatSink.number, "{01f681af-0f22-4725-a914-0d396114daf0}");
  Assert.notEqual(Ci.nsIParserUtils153.number, Ci.nsIParserUtils.number);
  Assert.notEqual(Ci.nsIExpatSink153.number, Ci.nsIExpatSink.number);

  Assert.equal(Ci.nsIParserUtils.SanitizerDropMedia, 1 << 5);
  Assert.equal(Ci.nsIParserUtils.SanitizerLogRemovals, undefined);
  Assert.equal(Ci.nsIParserUtils153.SanitizerLogRemovals, 1 << 6);
});

add_task(function test_parser_utils() {
  const utils = Cc["@mozilla.org/parserutils;1"].createInstance(
    Ci.nsIParserUtils
  );
  Assert.equal(typeof utils.sanitize, "function");
  Assert.equal(typeof utils.convertToPlainText, "function");
  Assert.equal(typeof utils.parseFragment, "function");
  Assert.ok(!("removeConditionalCSS" in utils));

  Assert.equal(
    utils.sanitize("<p>a<script>x()</script></p>", 0),
    utils
      .QueryInterface(Ci.nsIParserUtils153)
      .sanitize("<p>a<script>x()</script></p>", 0)
  );
  Assert.ok(!utils.sanitize("<script>x()</script>", 0).includes("script"));
  Assert.equal(utils.convertToPlainText("<p>hello</p>", 0, 0).trim(), "hello");

  const utils153 = Cc["@mozilla.org/parserutils;1"]
    .createInstance(Ci.nsIParserUtils)
    .QueryInterface(Ci.nsIParserUtils153);
  Assert.equal(typeof utils153.removeConditionalCSS, "function");
});

add_task(function test_parse_fragment_52() {
  const browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());
  const doc = browser.document;
  const utils = Cc["@mozilla.org/parserutils;1"].createInstance(
    Ci.nsIParserUtils
  );
  // 52 signature: (fragment, flags, isXML, baseURI, element).
  const frag = utils.parseFragment(
    "<b>bold</b>",
    0,
    false,
    Services.io.newURI("http://example.com/"),
    doc.documentElement
  );
  Assert.equal(frag.textContent, "bold");
});
