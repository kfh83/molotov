// nsIStackFrame and nsIException are declared as in Firefox 52. The later
// nsIStackFrame lives on as nsIStackFrame153 (filename153, caller153 and
// asyncCaller153 are its members whose types differ from 52's), implemented
// by the same frames.

function innerFrame() {
  return Components.stack;
}

function run_test() {
  Assert.equal(
    Ci.nsIStackFrame.number,
    "{28bfb2a2-5ea6-4738-918b-049dc4d51f0b}"
  );
  Assert.equal(
    Ci.nsIException.number,
    "{4371b5bf-6845-487f-8d9d-3f1e4a9badd2}"
  );
  Assert.notEqual(Ci.nsIStackFrame153.number, Ci.nsIStackFrame.number);

  const frame = Components.stack;
  Assert.ok(frame instanceof Ci.nsIStackFrame);
  Assert.equal(frame.language, 2);
  Assert.equal(frame.languageName, "JavaScript");
  Assert.equal(frame.sourceLine, "");
  Assert.ok(frame.filename.endsWith("test_nsIStackFrame_52.js"));
  Assert.equal(frame.name, "run_test");
  Assert.ok(frame.lineNumber > 0);
  Assert.ok(frame.toString().includes("run_test"));
  Assert.ok(!("sourceId" in frame));
  Assert.ok(!("filename153" in frame));
  Assert.ok(!("caller153" in frame));

  const inner = innerFrame();
  Assert.equal(inner.name, "innerFrame");
  const caller = inner.caller;
  Assert.equal(caller.name, "run_test");
  Assert.equal(caller.languageName, "JavaScript");
  Assert.ok(!("sourceId" in caller));
  Assert.ok(inner.formattedStack.includes("innerFrame"));

  const frame153 = inner.QueryInterface(Ci.nsIStackFrame153);
  Assert.equal(frame153.filename153, inner.filename);
  Assert.equal(typeof frame153.sourceId, "number");
  Assert.equal(frame153.caller153.lineNumber, caller.lineNumber);
  Assert.equal(frame153.nativeSavedFrame.functionDisplayName, "innerFrame");

  const ex = new Components.Exception("boom", Cr.NS_ERROR_FAILURE);
  Assert.ok(ex instanceof Ci.nsIException);
  Assert.notEqual(Ci.nsIException153.number, Ci.nsIException.number);
  Assert.ok(ex instanceof Ci.nsIException153);
  Assert.equal(ex.result, Cr.NS_ERROR_FAILURE);
  const location = ex.location;
  Assert.ok(location instanceof Ci.nsIStackFrame);
  Assert.equal(location.name, "run_test");
  Assert.equal(location.languageName, "JavaScript");
  Assert.ok(!("sourceId" in location));

  const ex2 = new Components.Exception("boom", {
    result: Cr.NS_ERROR_FAILURE,
    stack: inner,
  });
  Assert.equal(ex2.location.name, "innerFrame");
}
