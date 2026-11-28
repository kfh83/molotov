/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIFormFillController beside the later nsIFormFillController153.

function getController() {
  return Cc["@mozilla.org/satchel/form-fill-controller;1"].getService(
    Ci.nsIFormFillController
  );
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIFormFillController.number,
    "{07f0a0dc-f6e9-4cdd-a55f-56d770523a4c}"
  );
  Assert.notEqual(
    Ci.nsIFormFillController153.number,
    Ci.nsIFormFillController.number
  );
  // 52's nsIFormAutoCompleteObserver keeps its IID; the later observer moved.
  Assert.equal(
    Ci.nsIFormAutoCompleteObserver.number,
    "{604419ab-55a0-4831-9eca-1b9e67cc4751}"
  );
  Assert.notEqual(
    Ci.nsIFormFillCompleteObserver.number,
    Ci.nsIFormAutoCompleteObserver.number
  );
});

add_task(function test_members() {
  let ffc = getController();
  Assert.ok(ffc instanceof Ci.nsIFormFillController153);
  Assert.ok(ffc instanceof Ci.nsIAutoCompleteInput);
  Assert.ok(ffc instanceof Ci.nsIAutoCompleteInput153);
  // 52 members.
  for (let name of [
    "attachToBrowser",
    "detachFromBrowser",
    "markAsLoginManagerField",
    "showPopup",
    "setTextValueWithReason",
    "onTextEntered",
  ]) {
    Assert.equal(typeof ffc[name], "function", name);
  }
  Assert.equal(ffc.focusedInput, null);
  Assert.equal(ffc.showCommentColumn, false);
  Assert.equal(ffc.showImageColumn, false);
  Assert.throws(
    () => (ffc.showCommentColumn = true),
    /NS_ERROR_NOT_IMPLEMENTED/
  );
  // 52's onTextEntered answers whether the enter was prevented.
  Assert.equal(ffc.onTextEntered(null), false);
  // 153 members.
  for (let name of [
    "markAsAutoCompletableField",
    "addFocusListener",
    "onTextEntered153",
  ]) {
    Assert.equal(typeof ffc[name], "function", name);
  }
  Assert.equal(ffc.controlledElement, null);
  Assert.equal(ffc.passwordPopupAutomaticallyOpened, false);
});

add_task(function test_attach_to_browser() {
  let ffc = getController();
  let wb = Services.appShell.createWindowlessBrowser(false);
  let docShell = wb.docShell.QueryInterface(Ci.nsIDocShell);
  let popup = {
    selectedIndex: -1,
    popupOpen: false,
    overrideValue: "",
    input: null,
    openAutocompletePopup() {},
    closePopup() {},
    invalidate() {},
    selectBy() {},
    QueryInterface: ChromeUtils.generateQI(["nsIAutoCompletePopup"]),
  };

  Assert.throws(
    () => ffc.attachToBrowser(null, popup),
    /NS_ERROR_ILLEGAL_VALUE/
  );
  ffc.attachToBrowser(docShell, popup);
  ffc.detachFromBrowser(docShell);
  Assert.throws(() => ffc.detachFromBrowser(docShell), /NS_ERROR_FAILURE/);

  // markAsLoginManagerField takes 52's nsIDOMHTMLInputElement.
  let input = wb.document.createElement("input");
  ffc.markAsLoginManagerField(input);
  Assert.equal(ffc.focusedInput, null, "the field is not focused");

  wb.close();
});
