/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's CSSOM interfaces: IIDs, and QueryInterface from the 153
// objects (through instanceof, which QIs the reflected native object).

const IIDS_52 = {
  nsIDOMCSSRule: "{4d6b3bad-f53c-4585-82f6-62982e27ede8}",
  nsIDOMCSSRuleList: "{a6cf90c0-15b3-11d2-932e-00805f8add32}",
  nsIDOMCSSStyleRule: "{b5e9af48-a7c2-4f88-aae3-58307af4b5a5}",
  nsIDOMCSSImportRule: "{d3b2b914-01ef-4663-beda-a6475a26f491}",
  nsIDOMCSSGroupingRule: "{a0e3324a-f911-4baf-9591-5322c76cbb0d}",
  nsIDOMCSSConditionRule: "{44da41b2-5660-415d-8692-eae805776103}",
  nsIDOMCSSMediaRule: "{6cf9c5b2-fa0f-43c0-aa50-ef85b4756e3a}",
  nsIDOMCSSSupportsRule: "{0b9e63a1-1bd7-4caf-850e-148b762b14d2}",
  nsIDOMCSSMozDocumentRule: "{2d0cef9d-c1b2-4c6c-9003-fa83040626d1}",
  nsIDOMCSSFontFaceRule: "{db971017-fe0c-4529-972c-8217f2fee217}",
  nsIDOMCSSFontFeatureValuesRule: "{a343d27f-1da6-4fc3-9355-d4ca434f958e}",
  nsIDOMCSSKeyframeRule: "{a281a8b4-eaa2-49a8-8b97-acc2814a57c9}",
  nsIDOMCSSKeyframesRule: "{400f4b70-ad0a-4047-aba4-ee8019f6b907}",
  nsIDOMCSSPageRule: "{c119072b-7d2f-4aeb-a90d-e2d6b606c32a}",
  nsIDOMCSSCounterStyleRule: "{9b5e48ce-d84c-4e31-aff5-34e9f4141313}",
  nsIDOMCSSUnknownRule: "{98f4c27b-fb35-4355-8fd9-546c4697d71a}",
  nsIDOMCounter: "{31adb439-0055-402d-9b1d-d5ca94f3f55b}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  Assert.equal(Ci.nsIDOMCSSRule.STYLE_RULE, 1);
  Assert.equal(Ci.nsIDOMCSSRule.FONT_FEATURE_VALUES_RULE, 14);
});

add_task(async function test_rules() {
  let browser = Services.appShell.createWindowlessBrowser(false);
  let doc = browser.document;
  let style = doc.createElement("style");
  style.textContent = `
    p { color: red }
    @media screen { a { color: blue } }
    @supports (display: block) { b {} }
    @font-face { font-family: x; src: url(x.woff) }
    @page { margin: 1cm }
    @keyframes k { from { top: 0 } }
    @counter-style c { system: cyclic; symbols: a }
    @font-feature-values x { @styleset { a: 1 } }
  `;
  (doc.head || doc.documentElement).appendChild(style);
  let rules = style.sheet.cssRules;
  let [styleRule, media, supports, fontFace, page, keyframes, counter, ffv] =
    rules;

  Assert.ok(rules instanceof Ci.nsIDOMCSSRuleList);
  const expect = [
    [styleRule, "nsIDOMCSSStyleRule"],
    [media, "nsIDOMCSSMediaRule"],
    [supports, "nsIDOMCSSSupportsRule"],
    [fontFace, "nsIDOMCSSFontFaceRule"],
    [page, "nsIDOMCSSPageRule"],
    [keyframes, "nsIDOMCSSKeyframesRule"],
    [keyframes.cssRules[0], "nsIDOMCSSKeyframeRule"],
    [counter, "nsIDOMCSSCounterStyleRule"],
    [ffv, "nsIDOMCSSFontFeatureValuesRule"],
  ];
  for (let [rule, name] of expect) {
    Assert.ok(rule instanceof Ci.nsIDOMCSSRule, name + " is a CSSRule");
    Assert.ok(rule instanceof Ci[name], name);
  }
  Assert.ok(!(styleRule instanceof Ci.nsIDOMCSSMediaRule));
  Assert.ok(!(styleRule instanceof Ci.nsIDOMCSSGroupingRule));
  Assert.ok(media instanceof Ci.nsIDOMCSSGroupingRule);
  Assert.ok(media instanceof Ci.nsIDOMCSSConditionRule);
  Assert.ok(supports instanceof Ci.nsIDOMCSSConditionRule);
  Assert.ok(!(fontFace instanceof Ci.nsIDOMCSSConditionRule));
  // The tear-off keeps the 153 object's identity and reflector.
  Assert.equal(styleRule.selectorText, "p");
  Assert.equal(styleRule.type, Ci.nsIDOMCSSRule.STYLE_RULE);

  browser.close();
});

add_task(async function test_sheet_service() {
  let sss = Cc["@mozilla.org/content/style-sheet-service;1"].getService(
    Ci.nsIStyleSheetService
  );
  let uri = Services.io.newURI("data:text/css,p{color:green}");
  let sheet = sss.preloadSheet(uri, sss.AGENT_SHEET);
  Assert.ok(sheet, "preloadSheet returns the sheet through nsIDOMStyleSheet");
  Assert.equal(sheet.cssRules.length, 1);
  Assert.ok(sheet.cssRules instanceof Ci.nsIDOMCSSRuleList);
});
