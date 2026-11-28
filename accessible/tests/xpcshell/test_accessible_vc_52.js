/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// 52's virtual cursor change event and XBL accessible interfaces.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIAccessibleVirtualCursorChangeEvent.number,
    "{a58693b1-009e-4cc9-ae93-9c7d8f85cfdf}"
  );
  Assert.equal(
    Ci.nsIXBLAccessible.number,
    "{3716eb86-166b-445b-a94a-9b522fee96e6}"
  );
  Assert.equal(Ci.nsIAccessibleEvent.EVENT_VIRTUALCURSOR_CHANGED, 0x56);
});

add_task(function test_virtual_cursor_event() {
  let svc = Cc["@mozilla.org/accessibilityService;1"].getService(
    Ci.nsIAccessibilityService
  );
  let browser = Services.appShell.createWindowlessBrowser(false);
  try {
    let acc = svc.getAccessibleFor153(browser.document);
    if (!acc) {
      info("No accessible for a windowless document; IID checks only");
      return;
    }
    let docAcc = acc.QueryInterface(Ci.nsIAccessibleDocument);
    let vc = docAcc.virtualCursor;

    let events = [];
    let observer = {
      observe(subject) {
        let event = subject.QueryInterface(Ci.nsIAccessibleEvent);
        if (
          event.eventType == Ci.nsIAccessibleEvent.EVENT_VIRTUALCURSOR_CHANGED
        ) {
          events.push(
            event.QueryInterface(Ci.nsIAccessibleVirtualCursorChangeEvent)
          );
        }
      },
    };
    Services.obs.addObserver(observer, "accessible-event");
    try {
      vc.position = acc;
    } finally {
      Services.obs.removeObserver(observer, "accessible-event");
    }

    Assert.equal(events.length, 1, "one virtual cursor change event");
    let event = events[0];
    Assert.equal(event.oldAccessible, null);
    Assert.equal(event.oldStartOffset, -1);
    Assert.equal(event.oldEndOffset, -1);
    Assert.equal(event.reason, Ci.nsIAccessiblePivot.REASON_NONE);
    Assert.equal(event.accessible, acc);
    Assert.ok(event instanceof Ci.nsIAccessibleEvent153);
  } finally {
    browser.close();
  }
});
