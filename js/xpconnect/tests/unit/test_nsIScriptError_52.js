// nsIScriptError is declared as in Firefox 52; the later declaration lives on
// nsIScriptError153, which the same objects implement. Its init methods and
// its ACString sourceName are named init153, initWithWindowID153 and
// sourceName153 there.

function createScriptError(iface) {
  return Cc["@mozilla.org/scripterror;1"].createInstance(iface);
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIScriptError.number,
    "{361be358-76f0-47aa-b37b-6ad833599e8d}"
  );
  Assert.notEqual(Ci.nsIScriptError153.number, Ci.nsIScriptError.number);
  Assert.equal(Ci.nsIScriptError.exceptionFlag, 0x2);
  Assert.equal(Ci.nsIScriptError.strictFlag, 0x4);
  Assert.ok(!("exceptionFlag" in Ci.nsIScriptError153));
  Assert.equal(Ci.nsIScriptError.warningFlag, Ci.nsIScriptError153.warningFlag);
});

add_task(function test_52_init() {
  const error = createScriptError(Ci.nsIScriptError);
  Assert.ok("sourceLine" in error);
  Assert.ok("initWithWindowID" in error);

  error.init(
    "test_nsIScriptError_52 message",
    "resource://test/file.js",
    "let x = 1;",
    3,
    4,
    Ci.nsIScriptError.warningFlag,
    "test category"
  );
  Assert.equal(error.errorMessage, "test_nsIScriptError_52 message");
  Assert.equal(error.sourceName, "resource://test/file.js");
  Assert.equal(error.sourceLine, "let x = 1;");
  Assert.equal(error.lineNumber, 3);
  Assert.equal(error.columnNumber, 4);
  Assert.equal(error.flags, Ci.nsIScriptError.warningFlag);
  Assert.equal(error.category, "test category");
  Assert.equal(error.innerWindowID, 0);

  const error153 = error.QueryInterface(Ci.nsIScriptError153);
  Assert.equal(error153.sourceName153, "resource://test/file.js");

  Services.console.logMessage(error);
  Assert.equal(
    Services.console.getMessageArray().at(-1).message,
    error.message
  );
});

add_task(function test_153_init() {
  const error = createScriptError(Ci.nsIScriptError153);
  error.init153(
    "test_nsIScriptError_52 message 153",
    "resource://test/file153.js",
    5,
    6,
    Ci.nsIScriptError153.errorFlag,
    "test category 153",
    false,
    true
  );
  Assert.equal(error.errorMessage, "test_nsIScriptError_52 message 153");
  Assert.equal(error.sourceName153, "resource://test/file153.js");
  Assert.equal(error.lineNumber, 5);
  Assert.equal(error.columnNumber, 6);
  Assert.equal(error.category, "test category 153");
  Assert.ok(error.isFromChromeContext);
  Assert.ok(!error.hasException);

  const error52 = error.QueryInterface(Ci.nsIScriptError);
  Assert.equal(error52.sourceName, "resource://test/file153.js");
  Assert.equal(error52.sourceLine, "");

  Services.console.logMessage(error);
  Assert.equal(
    Services.console.getMessageArray().at(-1).message,
    error.message
  );
});
