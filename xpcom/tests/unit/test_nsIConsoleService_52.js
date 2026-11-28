// nsIConsoleMessage and nsIConsoleService are declared as in Firefox 52; later
// additions live on nsIConsoleMessage153 and nsIConsoleService153, which the
// same objects implement. Members whose signature changed are named
// message153 and getMessageArray153 there.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIConsoleMessage.number,
    "{3aba9617-10e2-4839-83ae-2e6fc4df428b}"
  );
  Assert.equal(
    Ci.nsIConsoleService.number,
    "{0eb81d20-c37e-42d4-82a8-ca9ae96bdf52}"
  );
  Assert.notEqual(Ci.nsIConsoleMessage153.number, Ci.nsIConsoleMessage.number);
  Assert.notEqual(Ci.nsIConsoleService153.number, Ci.nsIConsoleService.number);
  Assert.equal(Ci.nsIConsoleMessage.warn, Ci.nsIConsoleMessage153.warn);
  Assert.ok(!("SuppressLog" in Ci.nsIConsoleService));
  Assert.equal(Ci.nsIConsoleService153.SuppressLog, 0);
});

add_task(function test_console_message() {
  const text = "test_nsIConsoleService_52 message";
  Services.console.logStringMessage(text);

  const messages = Services.console.getMessageArray();
  Assert.ok(Array.isArray(messages));
  const message = messages.at(-1).QueryInterface(Ci.nsIConsoleMessage);
  Assert.equal(message.message, text);
  Assert.equal(message.logLevel, Ci.nsIConsoleMessage.info);
  Assert.ok(!("microSecondTimeStamp" in message));
  Assert.ok(!("isForwardedFromContentProcess" in message));
  Assert.ok(!("message153" in message));

  const message153 = message.QueryInterface(Ci.nsIConsoleMessage153);
  Assert.equal(message153.message153, text);
  Assert.equal(
    Math.floor(message153.microSecondTimeStamp / 1000),
    message153.timeStamp
  );
  Assert.ok(!message153.isForwardedFromContentProcess);

  Assert.deepEqual(
    Services.console.getMessageArray153().map(m => m.message),
    Services.console.getMessageArray().map(m => m.message)
  );
});

add_task(function test_script_error() {
  const error = Cc["@mozilla.org/scripterror;1"].createInstance(
    Ci.nsIScriptError153
  );
  error.init153(
    "test_nsIConsoleService_52 error",
    "file.js",
    1,
    2,
    Ci.nsIScriptError.warningFlag,
    "test",
    false,
    true
  );
  Assert.ok(error instanceof Ci.nsIConsoleMessage);
  // Script errors carry class info listing both console message twins.
  Assert.ok("microSecondTimeStamp" in error);
  Assert.ok(error.message.includes("test_nsIConsoleService_52 error"));
  Assert.equal(error.logLevel, Ci.nsIConsoleMessage.warn);

  const error153 = error.QueryInterface(Ci.nsIConsoleMessage153);
  Assert.equal(error153.message153, error.message);
  error153.isForwardedFromContentProcess = true;
  Assert.ok(error153.isForwardedFromContentProcess);

  const console153 = Services.console.QueryInterface(Ci.nsIConsoleService153);
  console153.logMessageWithMode(error, Ci.nsIConsoleService153.SuppressLog);
  Assert.equal(
    console153.getMessageArray153().at(-1).message,
    error.message
  );
  console153.resetWindow(Number.MAX_SAFE_INTEGER);
});
