/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's nsIGfxInfo and nsIGfxInfoDebug beside their 153 twins.

add_task(function test_iids() {
  Assert.equal(Ci.nsIGfxInfo.number, "{1accd618-4c80-4703-9d29-ecf257d397c8}");
  Assert.ok(Ci.nsIGfxInfo153);
  Assert.notEqual(Ci.nsIGfxInfo153.number, Ci.nsIGfxInfo.number);
  Assert.equal(
    Ci.nsIGfxInfoDebug.number,
    "{ca7b0bc7-c67c-4b79-8270-ed7ba002af08}"
  );
  Assert.ok(Ci.nsIGfxInfoDebug153);
  Assert.notEqual(Ci.nsIGfxInfoDebug153.number, Ci.nsIGfxInfoDebug.number);
});

add_task(function test_constants() {
  Assert.equal(Ci.nsIGfxInfo.FEATURE_DIRECT2D, 1);
  Assert.equal(Ci.nsIGfxInfo.FEATURE_OPENGL_LAYERS, 5);
  Assert.equal(Ci.nsIGfxInfo.FEATURE_DX_INTEROP2, 19);
  Assert.equal(Ci.nsIGfxInfo.FEATURE_STATUS_OK, 1);
  Assert.equal(Ci.nsIGfxInfo.FEATURE_BLOCKED_MISMATCHED_VERSION, 7);
});

add_task(function test_52_members() {
  // The service has class info listing both twins (52 first), so its wrapper
  // shows 52's members under their names and 153's renamed ones.
  let gfxInfo = Cc["@mozilla.org/gfx/info;1"].getService(Ci.nsIGfxInfo);
  for (let m of [
    "D2DEnabled",
    "adapterRAM",
    "getWebGLParameter",
    "getFeatureStatus",
    "getFailures",
    "adapterRAM153",
    "getFailures153",
    "getFeatureStatus153",
    "getFeatureSuggestedDriverVersion153",
  ]) {
    Assert.ok(m in gfxInfo, `member ${m}`);
  }
  Assert.equal(gfxInfo.FEATURE_DIRECT2D, 1);
  Assert.throws(
    () => gfxInfo.getWebGLParameter("vendor"),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  Assert.equal(typeof gfxInfo.adapterRAM, "string");
  Assert.equal(gfxInfo.D2DEnabled, false);

  let status = gfxInfo.getFeatureStatus(Ci.nsIGfxInfo.FEATURE_OPENGL_LAYERS);
  Assert.ok(status >= 1 && status <= 7, `52 status ${status}`);
  Assert.throws(
    () => gfxInfo.getFeatureStatus(0),
    /NS_ERROR_(INVALID_ARG|ILLEGAL_VALUE)/
  );

  let info153 = gfxInfo.QueryInterface(Ci.nsIGfxInfo153);

  // xpcshell never starts gfxPlatform, so there is no log forwarder to read
  // failures from; 52's getFailures returned NS_ERROR_UNEXPECTED then too.
  Assert.throws(() => gfxInfo.getFailures({}, {}), /NS_ERROR_UNEXPECTED/);
  Assert.throws(() => info153.getFailures153({}), /NS_ERROR_UNEXPECTED/);

  Assert.equal(typeof info153.adapterRAM153, "number");
  Assert.equal(gfxInfo.adapterRAM, String(info153.adapterRAM153));
  Assert.equal(typeof info153.getFeatureStatusStr("OPENGL_LAYERS"), "string");
});
