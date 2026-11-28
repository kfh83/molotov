// nsIGIOService and nsIGIOMimeApp are declared as in Firefox 52; the later
// declarations live on nsIGIOService153 and nsIGIOMimeApp153 (an
// nsIHandlerApp153), which the same GIO objects implement. GTK builds only.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIGIOService.number,
    "{eda22a30-84e1-4e16-9ca0-cd1553c2b34a}"
  );
  Assert.notEqual(Ci.nsIGIOService153.number, Ci.nsIGIOService.number);
  Assert.equal(
    Ci.nsIGIOMimeApp.number,
    "{ca6bad0c-8a48-48ac-82c7-27bb8f510fbe}"
  );
  Assert.notEqual(Ci.nsIGIOMimeApp153.number, Ci.nsIGIOMimeApp.number);
});

add_task(function test_shapes() {
  const sandbox = Cu.Sandbox(
    Services.scriptSecurityManager.getSystemPrincipal(),
    { freshCompartment: true }
  );
  const result = Cu.evalInSandbox(
    `(() => {
      const Ci = Components.interfaces;
      const serviceOnly153 = ["getAppsForURIScheme", "findAppFromCommand",
                              "createHandlerAppFromAppId",
                              "isRunningUnderFlatpak", "getAppForMimeType153"];
      const gio = Components.classes["@mozilla.org/gio-service;1"]
        .getService(Ci.nsIGIOService);
      const r = {
        serviceOnly153On52: serviceOnly153.filter(n => n in gio),
        has52: ["getAppForURIScheme", "createAppFromCommand", "showURI"]
          .filter(n => n in gio),
      };
      const app = gio.createAppFromCommand("/bin/sh", "Molotov Shell");
      r.appHasLaunchWithURI = "launchWithURI" in app;
      r.appHasLaunch = "launch" in app;
      r.appName = app.name;
      const app153 = app.QueryInterface(Ci.nsIGIOMimeApp153);
      r.app153IsHandler =
        app153 instanceof Ci.nsIHandlerApp &&
        app153 instanceof Ci.nsIHandlerApp153;

      const gio153 = gio.QueryInterface(Ci.nsIGIOService153);
      r.serviceOnly153 = serviceOnly153.filter(n => n in gio153);
      r.flatpak = typeof gio153.isRunningUnderFlatpak;
      const created153 = gio153.createAppFromCommand153("/bin/sh", "Shell");
      r.created153IsHandler = created153 instanceof Ci.nsIHandlerApp;
      return r;
    })()`,
    sandbox
  );

  Assert.deepEqual(result.serviceOnly153On52, []);
  Assert.equal(result.has52.length, 3);
  Assert.equal(result.appName, "Molotov Shell");
  Assert.ok(result.appHasLaunch);
  Assert.ok(!result.appHasLaunchWithURI);
  Assert.ok(result.app153IsHandler);
  Assert.equal(result.serviceOnly153.length, 5);
  Assert.equal(result.flatpak, "boolean");
  Assert.ok(result.created153IsHandler);
});
