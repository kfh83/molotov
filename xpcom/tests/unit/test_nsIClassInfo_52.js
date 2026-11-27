// nsIClassInfo is declared as in Firefox 52 (getInterfaces(count), string
// contractID and classDescription, the 52 flag constants). The later
// declaration lives on as nsIClassInfo153 (interfaces, contractID153,
// classDescription153), implemented by the same class info objects.

const Pipe = Components.Constructor("@mozilla.org/pipe;1", "nsIPipe", "init");

function run_test() {
  Assert.equal(
    Ci.nsIClassInfo.number,
    "{a60569d7-d401-4677-ba63-2aa5971af25d}"
  );
  Assert.notEqual(Ci.nsIClassInfo153.number, Ci.nsIClassInfo.number);
  Assert.equal(Ci.nsIClassInfo.MAIN_THREAD_ONLY, 4);
  Assert.equal(Ci.nsIClassInfo.DOM_OBJECT, 8);
  Assert.equal(Ci.nsIClassInfo.PLUGIN_OBJECT, 16);
  Assert.equal(Ci.nsIClassInfo.CONTENT_NODE, 64);
  Assert.ok(!("MAIN_THREAD_ONLY" in Ci.nsIClassInfo153));

  // Class info implemented directly by the object (XPConnect).
  const componentsCI = Cr.QueryInterface(Ci.nsIClassInfo);
  Assert.ok("getInterfaces" in componentsCI);
  Assert.ok(!("interfaces" in componentsCI));
  Assert.ok(!("classDescription153" in componentsCI));
  Assert.equal(componentsCI.classDescription, "XPCComponents_Results");
  Assert.throws(
    () => componentsCI.contractID,
    e => e.result == Cr.NS_ERROR_NOT_AVAILABLE
  );
  const resultsIIDs = componentsCI.getInterfaces({}).map(iid => iid.number);
  Assert.equal(resultsIIDs.length, 2);
  Assert.equal(resultsIIDs[0], Ci.nsIXPCComponents_Results.number);
  const componentsCI153 = componentsCI.QueryInterface(Ci.nsIClassInfo153);
  Assert.equal(componentsCI153.classDescription153, "XPCComponents_Results");
  Assert.deepEqual(
    componentsCI153.interfaces.map(iid => iid.number),
    resultsIIDs
  );

  // Singleton class info from NS_IMPL_CLASSINFO (GenericClassInfo).
  const obsCI = Services.obs.QueryInterface(Ci.nsIClassInfo);
  Assert.ok(obsCI.flags & Ci.nsIClassInfo.SINGLETON_CLASSINFO);
  const obsIIDs = obsCI.getInterfaces({}).map(iid => iid.number);
  Assert.ok(obsIIDs.includes(Ci.nsIObserverService.number));
  Assert.deepEqual(
    Services.obs
      .QueryInterface(Ci.nsIClassInfo153)
      .interfaces.map(iid => iid.number),
    obsIIDs
  );

  // NS_IMPL_THREADSAFE_CI class info.
  const pipe = new Pipe(true, true, 1024, 1, null);
  const pipeCI = pipe.inputStream.QueryInterface(Ci.nsIClassInfo);
  Assert.ok(pipeCI.flags & Ci.nsIClassInfo.THREADSAFE);
  Assert.equal(pipeCI.classDescription, null);
  Assert.equal(pipeCI.contractID, null);
  Assert.ok(pipeCI.getInterfaces({}).length);
  Assert.equal(
    pipeCI.QueryInterface(Ci.nsIClassInfo153).classDescription153,
    null
  );
}
