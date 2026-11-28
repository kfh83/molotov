// nsISecureBrowserUI is declared as in Firefox 52 (init, setDocShell, state).
// The later declaration lives on as nsISecureBrowserUI153 (state,
// isSecureContext, secInfo). The object is owned by the top-level
// CanonicalBrowsingContext; its class info lists both interfaces, and the 52
// init/setDocShell are no-ops because the state comes from that browsing
// context.

"use strict";

function run_test() {
  Assert.equal(
    Ci.nsISecureBrowserUI.number,
    "{718c662a-f810-4a80-a6c9-0b1810ecade2}"
  );
  Assert.notEqual(
    Ci.nsISecureBrowserUI153.number,
    Ci.nsISecureBrowserUI.number
  );

  const browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());

  const ui = browser.browsingContext.secureBrowserUI;
  Assert.ok(ui);
  Assert.ok(ui instanceof Ci.nsISecureBrowserUI);
  Assert.ok(ui instanceof Ci.nsISecureBrowserUI153);

  const ifaces = ui.QueryInterface(Ci.nsIClassInfo153).interfaces;
  Assert.equal(ifaces[0].number, Ci.nsISecureBrowserUI153.number);
  Assert.equal(ifaces[1].number, Ci.nsISecureBrowserUI.number);

  for (const name of ["init", "setDocShell", "state"]) {
    Assert.ok(name in ui, name);
  }
  for (const name of ["isSecureContext", "secInfo"]) {
    Assert.ok(name in ui, name);
  }

  ui.init(browser.docShell.domWindow);
  ui.setDocShell(browser.docShell);
  Assert.equal(typeof ui.state, "number");
  Assert.equal(ui.isSecureContext, false);
  Assert.equal(ui.secInfo, null);
}
