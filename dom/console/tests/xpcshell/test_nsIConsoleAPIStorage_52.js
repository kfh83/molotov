/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIConsoleAPIStorage comes back as Firefox 52 declared it:
// recordEvent(id, outerId, event) notifying console-api-log-event. The later
// declaration is nsIConsoleAPIStorage153 with recordEvent153(id, event) and
// the log event listeners.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIConsoleAPIStorage.number,
    "{9e32a7b6-c4d1-4d9a-87b9-1ef6b75c27a9}"
  );
  Assert.ok(Ci.nsIConsoleAPIStorage153);
  Assert.notEqual(
    Ci.nsIConsoleAPIStorage153.number,
    Ci.nsIConsoleAPIStorage.number
  );
});

add_task(function test_member_shapes() {
  // The service is implemented in JS, so JS callers reach the object itself;
  // the 52 and 153 recordEvent shapes are separate methods.
  const storage = Cc["@mozilla.org/consoleAPI-storage;1"].getService(
    Ci.nsIConsoleAPIStorage
  );
  Assert.equal(storage.recordEvent.length, 3, "52 recordEvent(id, outerId, event)");
  Assert.equal(storage.recordEvent153.length, 2, "153 recordEvent153(id, event)");
  Assert.equal(typeof storage.getEvents, "function");
  Assert.equal(typeof storage.clearEvents, "function");
});

add_task(function test_both_twins_record() {
  const storage52 = Cc["@mozilla.org/consoleAPI-storage;1"].getService(
    Ci.nsIConsoleAPIStorage
  );
  const storage153 = storage52.QueryInterface(Ci.nsIConsoleAPIStorage153);
  Assert.ok(storage153);

  const id = "test_nsIConsoleAPIStorage_52";
  storage153.clearEvents(id);

  let notified = [];
  const observer = (subject, topic, data) => {
    notified.push({ topic, data });
  };
  Services.obs.addObserver(observer, "console-api-log-event");

  let listened = [];
  const listener = event => listened.push(event);
  storage153.addLogEventListener(
    listener,
    Services.scriptSecurityManager.getSystemPrincipal()
  );

  // 52: three arguments, with the outer ID passed to observers.
  storage52.recordEvent(id, "42", { arguments: ["from 52"] });
  // 153: two arguments.
  storage153.recordEvent153(id, { arguments: ["from 153"] });

  storage153.removeLogEventListener(listener);
  Services.obs.removeObserver(observer, "console-api-log-event");

  const events = storage52.getEvents(id);
  Assert.equal(events.length, 2);
  Assert.equal(events[0].arguments[0], "from 52");
  Assert.equal(events[1].arguments[0], "from 153");

  Assert.equal(listened.length, 2, "listeners hear both twins");
  Assert.equal(notified.length, 2, "both twins notify 52 observers");
  Assert.equal(notified[0].data, "42", "52 passes its outer ID");
  Assert.equal(notified[1].data, id, "153 event without ID falls back");

  storage52.clearEvents(id);
  Assert.equal(storage52.getEvents(id).length, 0);
});
