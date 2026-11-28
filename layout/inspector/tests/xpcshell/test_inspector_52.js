/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's inspector interfaces and the @mozilla.org/inspector/dom-utils;1
// service.

const domUtils = () =>
  Cc["@mozilla.org/inspector/dom-utils;1"].getService(Ci.inIDOMUtils);

function withDocument(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    let style = doc.createElement("style");
    style.textContent = "p, #a { color: red; }";
    doc.head.appendChild(style);
    let p = doc.createElement("p");
    p.id = "a";
    p.textContent = "Hello";
    p.appendChild(doc.createElement("span")).id = "b";
    doc.body.appendChild(p);
    aTest(doc, style, p);
  } finally {
    browser.close();
  }
}

add_task(function test_iids() {
  const iids = {
    inICSSValueSearch: "{e0d39e48-1dd1-11b2-81bd-9a0c117f0736}",
    inIDOMUtils: "{362e98c3-82c2-4ad8-8dcb-00e8e4eab497}",
    inIDOMView: "{fbb67442-27a3-483c-8eb2-29c3eed7514c}",
    inISearchObserver: "{46226d9b-e398-4106-8d9b-225d4d0589f5}",
    inISearchProcess: "{d5fa765b-2448-4686-b7c1-5ff13acb0fc9}",
    nsIDOMFontFace: "{9a3b1272-6585-4f41-b08f-fdc5da444cd0}",
    nsIDOMFontFaceList: "{2538579c-9472-4fd9-8dc1-d44ce4c1b7ba}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
  }
});

add_task(function test_colors() {
  let utils = domUtils();
  Assert.ok(utils.isValidCSSColor("red"));
  Assert.ok(utils.isValidCSSColor("#123456"));
  Assert.ok(!utils.isValidCSSColor("nonsense"));

  let rgb = utils.colorNameToRGB("red");
  Assert.deepEqual([rgb.r, rgb.g, rgb.b], [255, 0, 0]);
  rgb = utils.colorNameToRGB("Grey");
  Assert.deepEqual([rgb.r, rgb.g, rgb.b], [128, 128, 128]);
  Assert.throws(() => utils.colorNameToRGB("#fff"), /NS_ERROR_ILLEGAL_VALUE/);
  Assert.throws(() => utils.colorNameToRGB("canvas"), /NS_ERROR_ILLEGAL_VALUE/);
  Assert.throws(
    () => utils.colorNameToRGB("transparent"),
    /NS_ERROR_ILLEGAL_VALUE/
  );

  Assert.equal(utils.rgbToColorName(255, 0, 0), "red");
  Assert.throws(() => utils.rgbToColorName(1, 2, 3), /NS_ERROR_ILLEGAL_VALUE/);

  let rgba = utils.colorToRGBA("rgba(255, 0, 0, 0.5)");
  Assert.equal(rgba.r, 255);
  Assert.equal(rgba.g, 0);
  Assert.equal(rgba.b, 0);
  Assert.equal(rgba.a, 0.5);
  Assert.equal(utils.colorToRGBA("nonsense"), null);
});

add_task(function test_properties() {
  let utils = domUtils();

  let names = utils.getCSSPropertyNames();
  Assert.ok(names.includes("color"));
  Assert.ok(names.includes("margin"));
  let longhands = utils.getCSSPropertyNames(utils.EXCLUDE_SHORTHANDS);
  Assert.ok(longhands.includes("margin-top"));
  Assert.ok(!longhands.includes("margin"));

  Assert.ok(utils.cssPropertyIsShorthand("margin"));
  Assert.ok(!utils.cssPropertyIsShorthand("color"));
  Assert.throws(
    () => utils.cssPropertyIsShorthand("no-such-property"),
    /NS_ERROR_FAILURE/
  );

  Assert.ok(utils.getSubpropertiesForCSSProperty("margin").includes("margin-top"));
  Assert.deepEqual(utils.getSubpropertiesForCSSProperty("color"), ["color"]);

  Assert.ok(utils.isInheritedProperty("color"));
  Assert.ok(!utils.isInheritedProperty("margin-top"));
  Assert.ok(utils.isInheritedProperty("--custom"));
  Assert.ok(!utils.isInheritedProperty("no-such-property"));

  Assert.ok(utils.getCSSValuesForProperty("display").includes("block"));
  Assert.throws(
    () => utils.getCSSValuesForProperty("no-such-property"),
    /NS_ERROR_FAILURE/
  );

  Assert.ok(utils.cssPropertyIsValid("color", "red"));
  Assert.ok(utils.cssPropertyIsValid("color", "red !important"));
  Assert.ok(!utils.cssPropertyIsValid("color", "12px"));
  Assert.ok(!utils.cssPropertyIsValid("no-such-property", "red"));

  Assert.ok(utils.cssPropertySupportsType("color", utils.TYPE_COLOR));
  Assert.ok(utils.cssPropertySupportsType("width", utils.TYPE_LENGTH));
  Assert.ok(utils.cssPropertySupportsType("width", utils.TYPE_PERCENTAGE));
  Assert.ok(!utils.cssPropertySupportsType("width", utils.TYPE_COLOR));
  Assert.ok(utils.cssPropertySupportsType("margin", utils.TYPE_LENGTH));
  Assert.ok(utils.cssPropertySupportsType("transition-duration", utils.TYPE_TIME));
  Assert.ok(utils.cssPropertySupportsType("z-index", utils.TYPE_NUMBER));
  Assert.ok(!utils.cssPropertySupportsType("border", utils.TYPE_URL));
  Assert.throws(
    () => utils.cssPropertySupportsType("color", 99),
    /NS_ERROR_NOT_AVAILABLE/
  );

  let pseudos = utils.getCSSPseudoElementNames();
  Assert.ok(pseudos.includes(":before"));
  Assert.ok(!pseudos.some(name => name.startsWith("::")));
});

add_task(function test_lexer() {
  let lexer = domUtils().getCSSLexer("a { color: red }");
  let token = lexer.nextToken();
  Assert.equal(token.text, "a");
});

add_task(function test_nodes() {
  let utils = domUtils();
  withDocument((doc, style, p) => {
    let span = doc.getElementById("b");
    Assert.equal(utils.getParentForNode(span, false), p);
    Assert.equal(utils.getParentForNode(span, true), p);
    Assert.equal(utils.getChildrenForNode(p, false).length, 2);
    Assert.equal(utils.getChildrenForNode(p, true).length, 2);

    Assert.ok(utils.isIgnorableWhitespace(doc.createTextNode("  ")));
    Assert.ok(!utils.isIgnorableWhitespace(doc.createTextNode("text")));

    Assert.equal(utils.getBindingURLs(p).length, 0);

    Assert.ok(!utils.hasPseudoClassLock(p, ":hover"));
    utils.addPseudoClassLock(p, ":hover");
    Assert.ok(utils.hasPseudoClassLock(p, ":hover"));
    utils.removePseudoClassLock(p, ":hover");
    Assert.ok(!utils.hasPseudoClassLock(p, ":hover"));
    utils.addPseudoClassLock(p, ":active");
    utils.clearPseudoClassLocks(p);
    Assert.ok(!utils.hasPseudoClassLock(p, ":active"));

    Assert.equal(typeof utils.getContentState(p), "number");
    utils.scrollElementIntoView(p);
  });
});

add_task(function test_style_rules() {
  let utils = domUtils();
  withDocument((doc, style, p) => {
    let sheets = utils.getAllStyleSheets(doc);
    Assert.ok(sheets.some(sheet => sheet.ownerNode == style));

    let rules = utils.getCSSStyleRules(p);
    Assert.ok(rules.length >= 1);
    let rule = rules.queryElementAt(rules.length - 1, Ci.nsIDOMCSSStyleRule);
    Assert.equal(utils.getSelectorCount(rule), 2);
    Assert.equal(utils.getSelectorText(rule, 0), "p");
    Assert.equal(utils.getSelectorText(rule, 1), "#a");
    Assert.equal(utils.getSpecificity(rule, 0), 1);
    Assert.equal(utils.getSpecificity(rule, 1), 0x10000);
    Assert.throws(
      () => utils.getSelectorText(rule, 2),
      /NS_ERROR_ILLEGAL_VALUE/
    );
    Assert.ok(utils.selectorMatchesElement(p, rule, 0));
    Assert.ok(!utils.selectorMatchesElement(doc.body, rule, 1));
    Assert.equal(utils.getRuleColumn(rule), 1);
    Assert.equal(utils.getRelativeRuleLine(rule), 1);
  });
});

add_task(function test_used_font_faces() {
  let utils = domUtils();
  withDocument((doc, style, p) => {
    let range = doc.createRange();
    range.selectNodeContents(p);
    let faces = utils.getUsedFontFaces(range);
    Assert.ok(faces instanceof Ci.nsIDOMFontFaceList);
    Assert.ok(faces.length >= 1);
    let face = faces.item(0).QueryInterface(Ci.nsIDOMFontFace);
    Assert.ok(face.name.length > 0);
    Assert.ok(face.CSSFamilyName.length > 0);
    Assert.equal(face.rule, null);
    Assert.equal(face.srcIndex, -1);
    Assert.equal(face.URI, "");
    Assert.throws(() => faces.item(faces.length), /NS_ERROR_ILLEGAL_VALUE/);
  });
});
