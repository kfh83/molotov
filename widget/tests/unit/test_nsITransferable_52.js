/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's nsITransferable, nsIFlavorDataProvider, nsIFormatConverter,
// nsIClipboard, nsIClipboardHelper, nsIDragService and nsIDragSession beside
// their 153 twins. The native objects have class info listing both twins, so
// their wrappers show both; names both declare resolve as noted in each test.

function newString(aData) {
  let str = Cc["@mozilla.org/supports-string;1"].createInstance(
    Ci.nsISupportsString
  );
  str.data = aData;
  return str;
}

function newTransferable() {
  let trans = Cc["@mozilla.org/widget/transferable;1"].createInstance(
    Ci.nsITransferable
  );
  trans.init(null);
  return trans;
}

function readUnicode(aClipboard) {
  let trans = newTransferable();
  trans.addDataFlavor("text/unicode");
  aClipboard.getData(trans, Ci.nsIClipboard.kGlobalClipboard);
  let data = {};
  let len = {};
  try {
    trans.getTransferData("text/unicode", data, len);
  } catch (e) {
    return "";
  }
  return data.value.QueryInterface(Ci.nsISupportsString).data;
}

add_task(function test_iids() {
  const iids = {
    nsITransferable: "{97e0c418-1c1e-4106-bad1-9fcb11dff2fe}",
    nsIFlavorDataProvider: "{7e225e5f-711c-11d7-9fae-000393636592}",
    nsIFormatConverter: "{948a0023-e3a7-11d2-96cf-0060b0fb9956}",
    nsIClipboard: "{ceaa0047-647f-4b8e-ad1c-aff9fa62aa51}",
    nsIClipboardHelper: "{438307fd-0c68-4d79-922a-f6cc9550cd02}",
    nsIDragService: "{ebd6b3a2-af16-43af-a698-3091a087dd62}",
    nsIDragSession: "{25bce737-73f0-43c7-bc20-c71044a73c5a}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 differs`);
  }

  Assert.equal(Ci.nsITransferable.kFlavorHasDataProvider, 0);
  Assert.ok(!("kFlavorHasDataProvider" in Ci.nsITransferable153));
  Assert.equal(Ci.nsIClipboard.kSelectionClipboard, 0);
  Assert.equal(Ci.nsIClipboard.kGlobalClipboard, 1);
  Assert.equal(Ci.nsIClipboard.kFindClipboard, 2);
  Assert.equal(Ci.nsIClipboard.kSelectionCache, 3);
  Assert.equal(Ci.nsIClipboard153.kGlobalClipboard, 1);
  Assert.equal(Ci.nsIClipboardHelper153.Sensitive, 1);
  Assert.ok(!("Sensitive" in Ci.nsIClipboardHelper));
  Assert.equal(Ci.nsIDragService.DRAGDROP_ACTION_MOVE, 2);
});

add_task(function test_transferable() {
  let trans = Cc["@mozilla.org/widget/transferable;1"].createInstance(
    Ci.nsITransferable
  );
  Assert.ok("isLargeDataSet" in trans);
  // The 52 members keep the names; 153's colliding ones carry a 153 suffix.
  Assert.equal(trans.getTransferData.length, 3);
  Assert.equal(trans.setTransferData.length, 3);
  Assert.equal(trans.getAnyTransferData.length, 3);
  Assert.ok("getTransferData153" in trans);

  trans.init(null);
  trans.addDataFlavor("text/unicode");
  trans.setTransferData("text/unicode", newString("molotov"), 14);
  Assert.equal(trans.isLargeDataSet(), false);

  let data = {};
  let len = {};
  trans.getTransferData("text/unicode", data, len);
  Assert.equal(data.value.QueryInterface(Ci.nsISupportsString).data, "molotov");
  Assert.equal(len.value, 14);

  let flavors = trans.flavorsTransferableCanExport();
  Assert.ok(flavors instanceof Ci.nsIArray);
  Assert.equal(flavors.length, 1);
  Assert.equal(
    flavors.queryElementAt(0, Ci.nsISupportsCString).data,
    "text/unicode"
  );

  let flavor = {};
  trans.getAnyTransferData(flavor, data, len);
  Assert.equal(flavor.value, "text/unicode");
  Assert.equal(len.value, 14);

  let trans153 = trans.QueryInterface(Ci.nsITransferable153);
  Assert.deepEqual(trans153.flavorsTransferableCanExport153(), ["text/plain"]);
  let data153 = {};
  trans153.getTransferData153("text/plain", data153);
  Assert.equal(
    data153.value.QueryInterface(Ci.nsISupportsString).data,
    "molotov"
  );
  trans153.setTransferData153("text/plain", newString("later"));
  trans.getTransferData("text/unicode", data, len);
  Assert.equal(data.value.QueryInterface(Ci.nsISupportsString).data, "later");
  Assert.equal(len.value, 10);
});

add_task(function test_flavor_data_provider() {
  let provider = {
    QueryInterface: ChromeUtils.generateQI(["nsIFlavorDataProvider"]),
    getFlavorData(aTransferable, aFlavor, aData, aDataLen) {
      Assert.ok(aTransferable instanceof Ci.nsITransferable);
      Assert.equal(aFlavor, "text/unicode");
      aData.value = newString("lazy");
      aDataLen.value = 8;
    },
  };
  let trans = newTransferable();
  trans.addDataFlavor("text/unicode");
  trans.setTransferData("text/unicode", provider, 0);
  let data = {};
  let len = {};
  trans.getTransferData("text/unicode", data, len);
  Assert.equal(data.value.QueryInterface(Ci.nsISupportsString).data, "lazy");
  Assert.equal(len.value, 8);
});

add_task(function test_format_converter() {
  let conv = Cc["@mozilla.org/widget/htmlformatconverter;1"].createInstance(
    Ci.nsIFormatConverter
  );
  Assert.equal(conv.convert.length, 6);
  let input = conv.getInputDataFlavors();
  Assert.ok(input instanceof Ci.nsIArray);
  Assert.equal(input.queryElementAt(0, Ci.nsISupportsCString).data, "text/html");
  let output = [];
  let outputArray = conv.getOutputDataFlavors();
  for (let i = 0; i < outputArray.length; i++) {
    output.push(outputArray.queryElementAt(i, Ci.nsISupportsCString).data);
  }
  Assert.deepEqual(output, ["text/html", "text/unicode"]);
  Assert.ok(conv.canConvert("text/html", "text/unicode"));

  let html = newString("<b>bold</b>");
  let out = {};
  let outLen = {};
  conv.convert("text/html", html, 22, "text/html", out, outLen);
  Assert.equal(out.value.QueryInterface(Ci.nsISupportsString).data, html.data);
  Assert.equal(outLen.value, 22);

  let conv153 = conv.QueryInterface(Ci.nsIFormatConverter153);
  Assert.deepEqual(conv153.getOutputDataFlavors153(), [
    "text/html",
    "text/plain",
  ]);
});

add_task(function test_clipboard() {
  let clipboard = Cc["@mozilla.org/widget/clipboard;1"].getService(
    Ci.nsIClipboard
  );
  Assert.equal(typeof clipboard.supportsSelectionClipboard(), "boolean");
  Assert.equal(typeof clipboard.supportsFindClipboard(), "boolean");
  // 153's array form is hasDataMatchingFlavors153.
  Assert.equal(clipboard.hasDataMatchingFlavors.length, 3);

  let trans = newTransferable();
  trans.addDataFlavor("text/unicode");
  trans.setTransferData("text/unicode", newString("clip 52"), 14);
  clipboard.setData(trans, null, Ci.nsIClipboard.kGlobalClipboard);
  Assert.ok(
    clipboard.hasDataMatchingFlavors(
      ["text/unicode"],
      1,
      Ci.nsIClipboard.kGlobalClipboard
    )
  );
  Assert.equal(readUnicode(clipboard), "clip 52");

  let clipboard153 = clipboard.QueryInterface(Ci.nsIClipboard153);
  Assert.ok(
    clipboard153.hasDataMatchingFlavors153(
      ["text/plain"],
      Ci.nsIClipboard153.kGlobalClipboard
    )
  );

  clipboard.emptyClipboard(Ci.nsIClipboard.kGlobalClipboard);
  Assert.equal(readUnicode(clipboard), "");
});

add_task(function test_clipboard_helper() {
  let helper = Cc["@mozilla.org/widget/clipboardhelper;1"].getService(
    Ci.nsIClipboardHelper
  );
  helper.copyString("helper 52");
  Assert.equal(readUnicode(Services.clipboard), "helper 52");
  helper.copyStringToClipboard(
    "helper global",
    Ci.nsIClipboard.kGlobalClipboard
  );
  Assert.equal(readUnicode(Services.clipboard), "helper global");
  Assert.ok(helper instanceof Ci.nsIClipboardHelper153);
  // 153's optional arguments still work on the same name.
  helper.copyString("sensitive", null, Ci.nsIClipboardHelper153.Sensitive);
  Services.clipboard.emptyClipboard(Ci.nsIClipboard.kGlobalClipboard);
});

add_task(function test_drag_service() {
  let ds = Cc["@mozilla.org/widget/dragservice;1"].getService(
    Ci.nsIDragService
  );
  for (let m of [
    "invokeDragSession",
    "invokeDragSessionWithImage",
    "invokeDragSessionWithSelection",
    "getCurrentSession",
    "startDragSession",
    "endDragSession",
    "suppress",
    "unsuppress",
  ]) {
    Assert.ok(m in ds, `member ${m}`);
  }
  Assert.ok(ds instanceof Ci.nsIDragService153);
  Assert.ok(ds.QueryInterface(Ci.nsIDragService153).isMockService === false);
  Assert.equal(ds.getCurrentSession(), null);
  Assert.throws(() => ds.endDragSession(true), /NS_ERROR_FAILURE/);
  ds.suppress();
  ds.unsuppress();
});
