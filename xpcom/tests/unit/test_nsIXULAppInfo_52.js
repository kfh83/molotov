// nsIXULAppInfo is declared as in Firefox 52; later additions live on
// nsIXULAppInfo153, which the same object implements. The parent xpcshell
// process has no application data, so the app-info object only answers both
// interfaces in a content process.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIXULAppInfo.number,
    "{ddea4f31-3c5e-4769-ac68-21ab4b3d7845}"
  );
  Assert.notEqual(Ci.nsIXULAppInfo153.number, Ci.nsIXULAppInfo.number);
});

if (runningInParent) {
  add_task(async function test_in_content_process() {
    await run_test_in_child("test_nsIXULAppInfo_52.js");
  });
} else {
  add_task(function test_shapes() {
    // A fresh compartment gets its own wrapper for the app-info singleton, so
    // interfaces other code already queried (Services.appinfo) do not leak in.
    const sandbox = Cu.Sandbox(
      Services.scriptSecurityManager.getSystemPrincipal(),
      { freshCompartment: true }
    );
    const result = Cu.evalInSandbox(
      `(() => {
        const only153 = ["sourceURL", "updateURL", "remotingName"];
        const shared = ["vendor", "name", "ID", "version", "appBuildID",
                        "UAName", "platformVersion", "platformBuildID"];
        const appInfo = Components.classes["@mozilla.org/xre/app-info;1"]
          .getService(Components.interfaces.nsIXULAppInfo);
        const r = {
          only153On52: only153.filter(n => n in appInfo),
          sharedOn52: shared.filter(n => n in appInfo),
          vendor: appInfo.vendor,
        };
        const appInfo153 = appInfo.QueryInterface(
          Components.interfaces.nsIXULAppInfo153
        );
        r.only153On153 = only153.filter(n => n in appInfo153);
        r.vendor153 = appInfo153.vendor;
        r.sourceURL = appInfo153.sourceURL;
        return r;
      })()`,
      sandbox
    );
    Assert.deepEqual(result.only153On52, []);
    Assert.equal(result.sharedOn52.length, 8);
    Assert.deepEqual(result.only153On153, [
      "sourceURL",
      "updateURL",
      "remotingName",
    ]);
    Assert.equal(result.vendor153, result.vendor);
    Assert.equal(typeof result.sourceURL, "string");
  });
}
