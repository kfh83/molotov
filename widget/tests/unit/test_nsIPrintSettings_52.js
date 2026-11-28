/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's nsIPrintSettings, nsIPrintSettingsService and
// nsIPrintSettingsWin beside their 153 twins.

const CONTRACT = "@mozilla.org/gfx/printsettings-service;1";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIPrintSettings.number,
    "{ecc5cbad-57fc-4731-b0bd-09e865bd62ad}"
  );
  Assert.equal(
    Ci.nsIPrintSettingsService.number,
    "{841387c8-72e6-484b-9296-bf6eea80d58a}"
  );
  Assert.notEqual(Ci.nsIPrintSettings153.number, Ci.nsIPrintSettings.number);
  Assert.notEqual(
    Ci.nsIPrintSettingsService153.number,
    Ci.nsIPrintSettingsService.number
  );
  if (Services.appinfo.OS == "WINNT") {
    // Scriptable again, as in 52; the 153 twin is not scriptable.
    Assert.equal(
      Ci.nsIPrintSettingsWin.number,
      "{c63eed41-6ac5-459e-8a64-033eb9ad770a}"
    );
    Assert.ok(!("nsIPrintSettingsWin153" in Ci));
  }
});

add_task(function test_constants() {
  Assert.equal(Ci.nsIPrintSettings.kInitSaveOddEvenPages, 0x1);
  Assert.equal(Ci.nsIPrintSettings.kRangeSpecifiedPageRange, 1);
  Assert.equal(Ci.nsIPrintSettings.kFramesAsIs, 1);
  Assert.equal(Ci.nsIPrintSettings.kOutputFormatPS, 1);
  Assert.equal(Ci.nsIPrintSettings.kOutputDestinationFile, undefined);
  Assert.equal(Ci.nsIPrintSettings153.kOutputDestinationFile, 1);
  Assert.equal(Ci.nsIPrintSettings153.kDuplexFlipOnLongEdge, 1);
});

add_task(function test_service_52() {
  let svc = Cc[CONTRACT].getService(Ci.nsIPrintSettingsService);
  for (let m of [
    "globalPrintSettings",
    "newPrintSettings",
    "defaultPrinterName",
    "initPrintSettingsFromPrinter",
    "initPrintSettingsFromPrefs",
    "savePrintSettingsToPrefs",
  ]) {
    Assert.ok(m in svc, `52 member ${m}`);
  }
  for (let m of ["createNewPrintSettings", "lastUsedPrinterName"]) {
    Assert.ok(!(m in svc), `153 member ${m} absent`);
  }
  Assert.equal(svc.globalPrintSettings, svc.globalPrintSettings);
  Assert.ok(svc.newPrintSettings instanceof Ci.nsIPrintSettings);

  let svc153 = svc.QueryInterface(Ci.nsIPrintSettingsService153);
  Assert.ok(svc153.createNewPrintSettings() instanceof Ci.nsIPrintSettings153);
});

add_task(function test_settings_52() {
  let svc = Cc[CONTRACT].getService(Ci.nsIPrintSettingsService);
  let ps = svc.newPrintSettings;
  for (let m of [
    "SetPrintOptions",
    "GetPrintOptions",
    "GetPrintOptionsBits",
    "SetPrintOptionsBits",
    "startPageRange",
    "endPageRange",
    "printRange",
    "howToEnableFrameUI",
    "isCancelled",
    "printFrameTypeUsage",
    "printFrameType",
    "showPrintProgress",
    "paperName",
    "paperData",
    "printToFile",
    "title",
    "printerName",
  ]) {
    Assert.ok(m in ps, `52 member ${m}`);
  }
  for (let m of [
    "paperId",
    "numPagesPerSheet",
    "outputDestination",
    "pageRanges",
    "printSelectionOnly",
    "equivalentTo",
    "title153",
    "printerName153",
  ]) {
    Assert.ok(!(m in ps), `153 member ${m} absent`);
  }

  ps.title = "52 title";
  Assert.equal(ps.title, "52 title");
  ps.printerName = "Printer A";
  Assert.equal(ps.printerName, "Printer A");
  ps.toFileName = "out.pdf";
  Assert.equal(ps.toFileName, "out.pdf");
  ps.headerStrLeft = "&T";
  Assert.equal(ps.headerStrLeft, "&T");

  ps.SetPrintOptions(Ci.nsIPrintSettings.kEnableSelectionRB, true);
  Assert.ok(ps.GetPrintOptions(Ci.nsIPrintSettings.kEnableSelectionRB));
  Assert.equal(
    ps.GetPrintOptionsBits(),
    Ci.nsIPrintSettings.kPrintOddPages |
      Ci.nsIPrintSettings.kPrintEvenPages |
      Ci.nsIPrintSettings.kEnableSelectionRB
  );

  ps.howToEnableFrameUI = Ci.nsIPrintSettings.kFrameEnableAll;
  Assert.equal(ps.howToEnableFrameUI, Ci.nsIPrintSettings.kFrameEnableAll);
  ps.printFrameType = Ci.nsIPrintSettings.kEachFrameSep;
  Assert.equal(ps.printFrameType, Ci.nsIPrintSettings.kEachFrameSep);
  ps.showPrintProgress = false;
  Assert.ok(!ps.showPrintProgress);
  ps.paperData = 9;
  Assert.equal(ps.paperData, 9);
  ps.paperName = "iso_a4";
  Assert.equal(ps.paperName, "iso_a4");

  ps.startPageRange = 2;
  ps.endPageRange = 5;
  ps.printRange = Ci.nsIPrintSettings.kRangeSpecifiedPageRange;
  Assert.equal(ps.printRange, Ci.nsIPrintSettings.kRangeSpecifiedPageRange);
  Assert.equal(ps.startPageRange, 2);
  Assert.equal(ps.endPageRange, 5);

  ps.printToFile = true;
  Assert.ok(ps.printToFile);

  let clone = ps.clone();
  Assert.ok(clone instanceof Ci.nsIPrintSettings);
  Assert.equal(clone.paperName, "iso_a4");

  // The 153 twin sees the same state.
  let ps153 = ps.QueryInterface(Ci.nsIPrintSettings153);
  Assert.equal(ps153.paperId, "iso_a4");
  Assert.equal(ps153.title153, "52 title");
  Assert.equal(ps153.printerName153, "Printer A");
  Assert.deepEqual(ps153.pageRanges, [2, 5]);
  Assert.equal(
    ps153.outputDestination,
    Ci.nsIPrintSettings153.kOutputDestinationFile
  );
  ps.printRange = Ci.nsIPrintSettings.kRangeSelection;
  Assert.ok(ps153.printSelectionOnly);
  Assert.deepEqual(ps153.pageRanges, []);
});

add_task(function test_settings_win_52() {
  if (Services.appinfo.OS != "WINNT") {
    return;
  }
  let svc = Cc[CONTRACT].getService(Ci.nsIPrintSettingsService);
  let ps = svc.newPrintSettings;
  Assert.ok(ps instanceof Ci.nsIPrintSettingsWin);
});
