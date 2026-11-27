// nsIXULRuntime and nsICrashReporter are declared as in Firefox 52; the later
// declarations live on nsIXULRuntime153 and nsICrashReporter153, which the
// app-info object also implements. Services.appinfo exposes all of them.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIXULRuntime.number,
    "{a1b2e167-b748-42bf-ba85-996ec39062b9}"
  );
  Assert.notEqual(Ci.nsIXULRuntime153.number, Ci.nsIXULRuntime.number);
  Assert.equal(
    Ci.nsICrashReporter.number,
    "{4b74c39a-cf69-4a8a-8e63-169d81ad1ecf}"
  );
  Assert.notEqual(Ci.nsICrashReporter153.number, Ci.nsICrashReporter.number);

  Assert.equal(Ci.nsIXULRuntime.PROCESS_TYPE_PLUGIN, 1);
  Assert.equal(Ci.nsIXULRuntime.PROCESS_TYPE_RDD, undefined);
  Assert.equal(Ci.nsIXULRuntime153.PROCESS_TYPE_RDD, 7);
  Assert.equal(Ci.nsIXULRuntime153.PROCESS_TYPE_PLUGIN, undefined);
});

add_task(function test_services_appinfo() {
  Assert.ok("remoteType" in Services.appinfo);
  Assert.equal(typeof Services.appinfo.isOfficial, "boolean");
  Assert.equal(typeof Services.appinfo.annotateCrashReport153, "function");
});

add_task(function test_shapes() {
  // A fresh compartment gets its own wrapper for the app-info singleton, so
  // interfaces other code already queried (Services.appinfo) do not leak in.
  const sandbox = Cu.Sandbox(
    Services.scriptSecurityManager.getSystemPrincipal(),
    { freshCompartment: true }
  );
  const result = Cu.evalInSandbox(
    `(() => {
      const Ci = Components.interfaces;
      const runtimeOnly52 = ["multiprocessBlockPolicy", "ensureContentProcess",
                             "lastRunCrashID", "isReleaseOrBeta",
                             "isOfficialBranding", "isOfficial"];
      const runtimeOnly153 = ["remoteType", "fissionAutostart",
                              "maxWebProcessCount", "lastAppVersion"];
      const crashOnly52 = ["enabled", "setTelemetrySessionId"];
      const crashOnly153 = ["crashReporterEnabled", "annotateCrashReport153",
                            "removeCrashReportAnnotation", "getMinidumpForID"];
      const svc = Components.classes["@mozilla.org/xre/app-info;1"];
      const runtime = svc.getService(Ci.nsIXULRuntime);
      const r = {
        runtimeOnly52: runtimeOnly52.filter(n => n in runtime),
        runtimeOnly153On52: runtimeOnly153.filter(n => n in runtime),
        processType: runtime.processType,
        multiprocessBlockPolicy: runtime.multiprocessBlockPolicy,
        lastRunCrashID: runtime.lastRunCrashID,
        isOfficial: runtime.isOfficial,
      };
      const crash = runtime.QueryInterface(Ci.nsICrashReporter);
      r.crashOnly52 = crashOnly52.filter(n => n in crash);
      r.crashOnly153On52 = crashOnly153.filter(n => n in crash);
      r.enabled = crash.enabled;
      try {
        crash.annotateCrashReport("NotARealAnnotation", "x");
        r.badAnnotation = "no exception";
      } catch (e) {
        r.badAnnotation = e.result;
      }

      const runtime153 = runtime.QueryInterface(Ci.nsIXULRuntime153);
      r.runtimeOnly153 = runtimeOnly153.filter(n => n in runtime153);
      r.processType153 = runtime153.processType;
      r.remoteType = runtime153.remoteType;
      const crash153 = runtime.QueryInterface(Ci.nsICrashReporter153);
      r.crashOnly153 = crashOnly153.filter(n => n in crash153);
      r.enabled153 = crash153.crashReporterEnabled;
      return r;
    })()`,
    sandbox
  );

  Assert.equal(result.runtimeOnly52.length, 6);
  Assert.deepEqual(result.runtimeOnly153On52, []);
  Assert.equal(result.processType, Ci.nsIXULRuntime.PROCESS_TYPE_DEFAULT);
  Assert.equal(result.multiprocessBlockPolicy, 0);
  Assert.equal(result.lastRunCrashID, "");
  Assert.equal(typeof result.isOfficial, "boolean");

  Assert.deepEqual(result.crashOnly52, ["enabled", "setTelemetrySessionId"]);
  Assert.deepEqual(result.crashOnly153On52, []);
  Assert.equal(result.badAnnotation, Cr.NS_ERROR_INVALID_ARG);

  Assert.equal(result.runtimeOnly153.length, 4);
  Assert.equal(result.processType153, result.processType);
  Assert.equal(result.remoteType, null);
  Assert.equal(result.crashOnly153.length, 4);
  Assert.equal(result.enabled153, result.enabled);
});
