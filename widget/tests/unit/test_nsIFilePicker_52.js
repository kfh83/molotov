/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIFilePicker, nsIFilePickerShownCallback and nsIColorPicker
// beside their 153 twins.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIFilePicker.number,
    "{9285b984-02d3-46b4-9514-7da8c471a747}"
  );
  Assert.equal(
    Ci.nsIFilePickerShownCallback.number,
    "{0d79adad-b244-49a5-9997-2a8cad93fc44}"
  );
  Assert.equal(
    Ci.nsIColorPicker.number,
    "{de229d37-a8a6-46f1-969a-0c1de33d0ad7}"
  );
  Assert.notEqual(Ci.nsIFilePicker153.number, Ci.nsIFilePicker.number);
  Assert.notEqual(
    Ci.nsIFilePickerShownCallback153.number,
    Ci.nsIFilePickerShownCallback.number
  );
  Assert.notEqual(Ci.nsIColorPicker153.number, Ci.nsIColorPicker.number);
});

add_task(function test_constants() {
  Assert.equal(Ci.nsIFilePicker.modeOpen, 0);
  Assert.equal(Ci.nsIFilePicker.modeSave, 1);
  Assert.equal(Ci.nsIFilePicker.modeGetFolder, 2);
  Assert.equal(Ci.nsIFilePicker.modeOpenMultiple, 3);
  Assert.equal(Ci.nsIFilePicker.returnOK, 0);
  Assert.equal(Ci.nsIFilePicker.returnCancel, 1);
  Assert.equal(Ci.nsIFilePicker.returnReplace, 2);
  Assert.equal(Ci.nsIFilePicker.filterVideo, 0x200);
  Assert.equal(Ci.nsIFilePicker153.modeOpenMultiple, 3);
  Assert.equal(Ci.nsIFilePicker153.returnReplace, 2);
  for (let name of [
    "filterPDF",
    "captureNone",
    "captureDefault",
    "captureUser",
    "captureEnv",
  ]) {
    Assert.ok(!(name in Ci.nsIFilePicker), name + " is 153-only");
    Assert.ok(name in Ci.nsIFilePicker153, name + " is on the 153 twin");
  }
  Assert.equal(Ci.nsIFilePicker153.filterPDF, 0x400);
});

add_task(function test_file_picker() {
  let fp = Cc["@mozilla.org/filepicker;1"].createInstance(Ci.nsIFilePicker);
  for (let name of [
    "init",
    "show",
    "open",
    "mode",
    "appendFilters",
    "appendFilter",
    "defaultString",
    "defaultExtension",
    "filterIndex",
    "displayDirectory",
    "file",
    "fileURL",
    "files",
    "domFileOrDirectory",
    "domFileOrDirectoryEnumerator",
    "addToRecentDocs",
    "okButtonLabel",
  ]) {
    Assert.ok(name in fp, "52 member " + name);
  }
  // The class info lists both twins, so the 153 members are reachable too,
  // under their renamed names where 52 has a different member.
  for (let name of [
    "init153",
    "mode153",
    "isModeSupported",
    "appendRawFilter",
    "displaySpecialDirectory",
    "capture",
    "domFilesInWebKitDirectory",
  ]) {
    Assert.ok(name in fp, "153 member " + name);
  }
  Assert.ok(fp instanceof Ci.nsIFilePicker153);
  let fp153 = fp.QueryInterface(Ci.nsIFilePicker153);
  Assert.ok(fp153);

  Assert.equal(fp.mode, Ci.nsIFilePicker.modeOpen);
  Assert.equal(fp153.mode153, Ci.nsIFilePicker153.modeOpen);
  fp.defaultExtension = "txt";
  Assert.equal(fp153.defaultExtension, "txt");

  // NS_ERROR_INVALID_POINTER shares 0x80070057 with NS_ERROR_ILLEGAL_VALUE,
  // the name XPConnect reports.
  Assert.throws(
    () => fp.init(null, "", Ci.nsIFilePicker.modeOpen),
    /NS_ERROR_ILLEGAL_VALUE/
  );
  let wb = Services.appShell.createWindowlessBrowser(true);
  try {
    let win = wb.document.defaultView;
    Assert.throws(() => fp.init(win, "", 7), /NS_ERROR_ILLEGAL_VALUE/);
  } finally {
    wb.close();
  }
});

add_task(function test_color_picker() {
  let cp = Cc["@mozilla.org/colorpicker;1"].createInstance(Ci.nsIColorPicker);
  Assert.ok("init" in cp);
  Assert.ok("open" in cp);
  Assert.ok("init153" in cp);
  Assert.ok(cp instanceof Ci.nsIColorPicker153);
  Assert.ok(cp.QueryInterface(Ci.nsIColorPicker153));
  Assert.throws(
    () => cp.init(null, "", "#000000"),
    /NS_ERROR_ILLEGAL_VALUE/
  );
});
