/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The 52 accessibility interfaces are back under their 52 names and IIDs;
// the later declarations live on as nsIFoo153.

const IIDS_52 = {
  nsIAccessible: "{de2869d9-563c-4943-996b-31a4daa4d097}",
  nsIAccessibilityService: "{9a6f80fe-25cc-405c-9f8f-25869bc9f94e}",
  nsIAccessibleDocument: "{5cad5f91-fcce-40e7-913e-4671701d19b4}",
  nsIAccessibleEvent: "{20c69a40-6c2c-42a3-a578-6f4473aab9dd}",
  nsIAccessibleCaretMoveEvent: "{ed1982e4-57d7-41a8-8cd8-9023f809383e}",
  nsIAccessibleObjectAttributeChangedEvent:
    "{ce41add2-096e-4606-b1ca-7408c6d5b4c3}",
  nsIAccessiblePivot: "{81fe5144-059b-42db-bd3a-f6ce3158d5e9}",
  nsIAccessibleRelation: "{55b308c4-2ae4-46bc-b4cd-4d4370e0a660}",
  nsIAccessibleRole: "{05a9f33f-dcfd-4e7b-b825-138ba784c1f5}",
  nsIAccessibleStates: "{f1e0fbb7-fde4-4519-9383-2bcbee428513}",
  nsIAccessibleTable: "{cb0bf7b9-117e-40e2-9e46-189c3d43ce4a}",
  nsIAccessibleText: "{93ad2ca1-f12b-4ab9-a793-95d9fa9d1774}",
  nsIAccessibleTextRange: "{c4515623-55f9-4543-a3d5-c1e9afa588f4}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 has its own IID`);
  }
  Assert.ok(Ci.nsIAccessibleRetrieval, "52 nsIAccessibleRetrieval is back");
});

add_task(function test_constants() {
  // 52 numbering through the 52 interface, 153 numbering through the twin.
  Assert.equal(Ci.nsIAccessibleRole.ROLE_PUSHBUTTON, 43);
  Assert.equal(Ci.nsIAccessibleRole153.ROLE_PUSHBUTTON, 31);
  // 153-only constants are absent from the 52 interfaces.
  for (let [iface, name] of [
    ["nsIAccessibleRole", "ROLE_LANDMARK"],
    ["nsIAccessibleStates", "EXT_STATE_CURRENT"],
    ["nsIAccessibleText", "BOUNDARY_PARAGRAPH"],
    ["nsIAccessibleRelation", "RELATION_LINKS_TO"],
    ["nsIAccessibleEvent", "EVENT_ANNOUNCEMENT"],
  ]) {
    Assert.ok(!(name in Ci[iface]), `${iface} lacks ${name}`);
    Assert.ok(Ci[iface + "153"][name] > 0, `${iface}153 has ${name}`);
  }
});

add_task(async function test_service_and_document() {
  let svc = Cc["@mozilla.org/accessibilityService;1"].getService(
    Ci.nsIAccessibilityService
  );
  Assert.ok(svc instanceof Ci.nsIAccessibilityService);
  Assert.ok(svc instanceof Ci.nsIAccessibilityService153, "QI to the twin");
  Assert.equal(typeof svc.getAccessibleFor, "function");
  Assert.equal(typeof svc.getAccessibleFor153, "function");

  // 52 and 153 role strings name the same role under their own numbering.
  Assert.equal(
    svc.getStringRole(Ci.nsIAccessibleRole.ROLE_PUSHBUTTON),
    svc.getStringRole153(Ci.nsIAccessibleRole153.ROLE_PUSHBUTTON)
  );

  let browser = Services.appShell.createWindowlessBrowser(false);
  try {
    let doc = browser.document;
    let acc = svc.getAccessibleFor153(doc);
    if (!acc) {
      info("No accessible for a windowless document; service checks only");
      return;
    }
    Assert.ok(acc instanceof Ci.nsIAccessible);
    Assert.ok(acc instanceof Ci.nsIAccessible153);
    let docAcc = acc.QueryInterface(Ci.nsIAccessibleDocument);
    Assert.ok(docAcc.QueryInterface(Ci.nsIAccessibleDocument153));
    Assert.equal(docAcc.DOMDocument153, doc);
    Assert.equal(acc.DOMNode153, doc);
    Assert.equal(acc.role153, Ci.nsIAccessibleRole153.ROLE_DOCUMENT);
    Assert.equal(acc.role, Ci.nsIAccessibleRole.ROLE_DOCUMENT, "52 role");
    Assert.equal(acc.help, "", "52 help is empty");
    Assert.ok(docAcc.virtualCursor instanceof Ci.nsIAccessiblePivot);

    let rel = acc.getRelationByType(
      Ci.nsIAccessibleRelation153.RELATION_EMBEDDED_BY
    );
    Assert.ok(rel instanceof Ci.nsIAccessibleRelation);
    Assert.ok(rel instanceof Ci.nsIAccessibleRelation153);
  } finally {
    browser.close();
  }
});
