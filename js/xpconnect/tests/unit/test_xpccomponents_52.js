// nsIXPCComponents (with nsIXPCComponentsBase) and nsIXPCComponents_Utils are
// declared as in Firefox 52; the later declarations live on
// nsIXPCComponents153 and nsIXPCComponents_Utils153. The Components objects
// list both twins in their class info, so script sees the members of both.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIXPCComponents.number,
    "{aa28aaf6-70ce-4b03-9514-afe43c7dfda8}"
  );
  Assert.equal(
    Ci.nsIXPCComponentsBase.number,
    "{eeeada2f-86c0-4609-b2bf-4bf2351b1ce6}"
  );
  Assert.equal(
    Ci.nsIXPCComponents_Utils.number,
    "{86003fe3-ee9a-4620-91dc-eef8b1e58815}"
  );
  Assert.equal(
    Ci.nsIXPCComponents_InterfacesByID.number,
    "{f235ef76-9919-478b-aa0f-282d994ddf76}"
  );
  Assert.equal(
    Ci.nsIXPCComponents_ClassesByID.number,
    "{336a9590-4d19-11d3-9893-006008962422}"
  );
  Assert.equal(
    Ci.nsIXPCConstructor.number,
    "{c814ca20-e0dc-11d3-8f5f-0010a4e73d9a}"
  );
  Assert.equal(
    Ci.ScheduledGCCallback.number,
    "{71000535-b0fd-44d1-8ce0-909760e3953c}"
  );
  Assert.ok(!("nsIScheduledGCCallback" in Ci));
  Assert.notEqual(Ci.nsIXPCComponents153.number, Ci.nsIXPCComponents.number);
  Assert.notEqual(
    Ci.nsIXPCComponents_Utils153.number,
    Ci.nsIXPCComponents_Utils.number
  );
  // nsIXPCScriptable and its later twin are not scriptable.
  Assert.ok(!("nsIXPCScriptable" in Ci));
  Assert.ok(!("nsIXPCScriptable153" in Ci));
});

add_task(function test_components_object() {
  Assert.ok(Components instanceof Ci.nsIXPCComponents);
  Assert.ok(Components instanceof Ci.nsIXPCComponentsBase);
  Assert.ok(Components instanceof Ci.nsIXPCComponents153);
  Assert.ok("interfacesByID" in Components);
  Assert.ok("classesByID" in Components);
  Assert.equal(typeof Components.reportError, "function");
  Assert.ok(Components.isSuccessCode(Cr.NS_OK));
  Assert.equal(Components.utils, Cu);
});

add_task(function test_interfaces_by_id() {
  const iid = Components.interfacesByID[Ci.nsISupports.number];
  Assert.equal(iid.name, "nsISupports");
  Assert.ok(iid.equals(Ci.nsISupports));
  Assert.ok(
    Object.keys(Components.interfacesByID).includes(
      Ci.nsIXPCComponents.number
    )
  );
  Assert.equal(
    Components.interfacesByID["{00000000-0000-0000-0000-000000000000}"],
    undefined
  );
});

add_task(function test_classes_by_id() {
  const cid = "{929814d6-1dd2-11b2-8e08-82fa0a339b00}";
  const cls = Components.classesByID[cid];
  Assert.equal(cls.number, cid);
  Assert.equal(cls.name, cid);
  Assert.ok(cls.equals(Cc["@mozilla.org/moz/jssubscript-loader;1"]));
  const loader = cls.getService(Ci.mozIJSSubScriptLoader);
  Assert.ok(loader instanceof Ci.mozIJSSubScriptLoader);
  Assert.ok(Object.keys(Components.classesByID).includes(cid));
  Assert.equal(
    Components.classesByID["{00000000-0000-0000-0000-000000000000}"],
    undefined
  );
});

add_task(function test_utils_twins() {
  Assert.ok(Cu instanceof Ci.nsIXPCComponents_Utils);
  Assert.ok(Cu instanceof Ci.nsIXPCComponents_Utils153);
  // 52-only members.
  for (const name of [
    "getSandboxAddonId",
    "isCrossProcessWrapper",
    "getCrossProcessWrapperTag",
    "permitCPOWsInScope",
    "forcePermissiveCOWs",
    "forcePrivilegedComponentsForScope",
    "getComponentsForScope",
    "strict",
    "werror",
    "strict_mode",
    "ion",
    "getDOMClassInfo",
    "generateXPCWrappedJS",
    "getCompartmentLocation",
    "setAddonInterposition",
    "setAddonCallInterposition",
    "allowCPOWsInAddon",
    "now",
  ]) {
    Assert.ok(name in Cu, `Cu.${name}`);
  }
  // Later members stay reachable on the same object.
  Assert.equal(typeof Cu.isInAutomation, "boolean");
  Assert.ok("printStderr" in Cu);
  Assert.ok("getRealmLocation" in Cu);
});

add_task(function test_utils_52_members() {
  const start = Cu.now();
  Assert.greater(start, 0);
  Assert.greaterOrEqual(Cu.now(), start);

  Assert.equal(Cu.isCrossProcessWrapper({}), false);
  Assert.throws(() => Cu.getCrossProcessWrapperTag({}), /NS_ERROR_/);
  Cu.permitCPOWsInScope(globalThis);
  Cu.allowCPOWsInAddon("test@example.com", true);

  Assert.equal(
    Cu.getCompartmentLocation(globalThis),
    Cu.getRealmLocation(globalThis)
  );
  Assert.equal(Cu.getComponentsForScope(globalThis), Components);

  Assert.equal(Cu.strict, false);
  Cu.strict = false;
  Assert.throws(() => {
    Cu.strict = true;
  }, /NS_ERROR_NOT_IMPLEMENTED/);
  Assert.equal(Cu.werror, false);
  Assert.equal(Cu.strict_mode, false);
  Assert.equal(typeof Cu.ion, "boolean");

  const sandbox = Cu.Sandbox(null);
  Assert.equal(Cu.getSandboxAddonId(sandbox), undefined);
  Assert.equal(Cu.evalInSandbox("1 + 1", sandbox), 2);

  Assert.ok(Cu.generateXPCWrappedJS({}) instanceof Ci.nsISupports);
  Assert.throws(() => Cu.getDOMClassInfo("Window"), /NS_ERROR_NOT_AVAILABLE/);
  Assert.throws(
    () => Cu.setAddonCallInterposition(globalThis),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  Assert.ok(Cu.getObjectPrincipal(globalThis).isSystemPrincipal);

  Cu.reportError("test_xpccomponents_52 reportError");
  Cu.forceGC();
  Cu.forceShrinkingGC();
});

add_task(async function test_schedule_precise_gc() {
  await new Promise(resolve => Cu.schedulePreciseGC(resolve));
});
