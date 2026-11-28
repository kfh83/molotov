/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIScriptableUnescapeHTML and @mozilla.org/feed-unescapehtml;1 as in
// Firefox 52, served by nsParserUtils.

add_task(function test_iid() {
  Assert.equal(
    Ci.nsIScriptableUnescapeHTML.number,
    "{3ab244a9-f09d-44da-9e3f-ee4d67367f2d}"
  );
  Assert.equal(
    Components.ID("{10f2f5f0-f103-4901-980f-ba11bd70d60d}").number,
    Cm.QueryInterface(Ci.nsIComponentRegistrar)
      .contractIDToCID("@mozilla.org/feed-unescapehtml;1")
      .number
  );
});

add_task(function test_unescape() {
  const unescaper = Cc["@mozilla.org/feed-unescapehtml;1"].getService(
    Ci.nsIScriptableUnescapeHTML
  );
  Assert.equal(unescaper.unescape("<b>x</b>&amp;").trim(), "x&");
  Assert.ok(unescaper.QueryInterface(Ci.nsIParserUtils));

  const utils = Cc["@mozilla.org/parserutils;1"].createInstance(
    Ci.nsIScriptableUnescapeHTML
  );
  Assert.equal(utils.unescape("<p>a &lt; b</p>").trim(), "a < b");
});

add_task(function test_parse_fragment() {
  const browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());
  const doc = browser.document;
  const unescaper = Cc["@mozilla.org/feed-unescapehtml;1"].getService(
    Ci.nsIScriptableUnescapeHTML
  );
  const frag = unescaper.parseFragment(
    "<b>bold</b><script>x()</script>",
    false,
    Services.io.newURI("http://example.com/"),
    doc.documentElement
  );
  Assert.equal(frag.textContent, "bold");
  Assert.equal(frag.querySelector("script"), null);
  Assert.equal(frag.firstChild.localName, "b");
  doc.documentElement.appendChild(frag);
  Assert.equal(doc.documentElement.lastChild.localName, "b");

  const xfrag = unescaper.parseFragment(
    "<b xmlns='http://www.w3.org/1999/xhtml'>x</b>",
    true,
    null,
    doc.documentElement
  );
  Assert.equal(xfrag.textContent, "x");
});
