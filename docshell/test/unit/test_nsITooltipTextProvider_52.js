// nsITooltipTextProvider and nsITooltipListener are declared as in Firefox 52
// (getNodeText takes an nsIDOMNode, onShowTooltip takes wstrings). The later
// declarations live on as nsITooltipTextProvider153 (getNodeText153 taking a
// Node) and nsITooltipListener153 (onShowTooltip153 taking AStrings). The
// default provider in TooltipTextProvider.sys.mjs implements both.

"use strict";

add_task(function test_nsITooltipTextProvider_52() {
  Assert.equal(
    Ci.nsITooltipTextProvider.number,
    "{b128a1e6-44f3-4331-8fbe-5af360ff21ee}"
  );
  Assert.equal(
    Ci.nsITooltipListener.number,
    "{44b78386-1dd2-11b2-9ad2-e4eee2ca1916}"
  );
  Assert.notEqual(
    Ci.nsITooltipTextProvider153.number,
    Ci.nsITooltipTextProvider.number
  );
  Assert.notEqual(
    Ci.nsITooltipListener153.number,
    Ci.nsITooltipListener.number
  );

  let provider = Cc[
    "@mozilla.org/embedcomp/default-tooltiptextprovider;1"
  ].getService(Ci.nsITooltipTextProvider);
  Assert.equal(typeof provider.getNodeText, "function");
  // The JS service has no class info: script sees 153 members after a QI.
  Assert.equal(provider.QueryInterface(Ci.nsITooltipTextProvider153), provider);
  Assert.equal(typeof provider.getNodeText153, "function");

  let windowlessBrowser = Services.appShell.createWindowlessBrowser(false);
  let doc = windowlessBrowser.document;
  let el = doc.createElement("div");
  el.setAttribute("title", "molotov");
  doc.documentElement.appendChild(el);
  let plain = doc.createElement("span");
  doc.documentElement.appendChild(plain);

  let text = {};
  let dir = {};
  Assert.ok(provider.getNodeText(el, text, dir));
  Assert.equal(text.value, "molotov");
  Assert.ok(!provider.getNodeText(plain, {}, {}));

  text = {};
  Assert.ok(provider.getNodeText153(el, text, {}));
  Assert.equal(text.value, "molotov");
  Assert.ok(!provider.getNodeText153(plain, {}, {}));

  windowlessBrowser.close();
});
