/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The Firefox 52 image interfaces: 52 IIDs, both twins on the native objects,
// and 52-shaped calls.

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

function loadImage1() {
  let file = do_get_file("image1.png");
  let stream = Cc["@mozilla.org/network/file-input-stream;1"].createInstance(
    Ci.nsIFileInputStream
  );
  stream.init(file, -1, 0, 0);
  return stream;
}

add_task(function test_iids() {
  Assert.equal(Ci.imgIContainer.number, "{a8dbee24-ff86-4755-b40e-51175caf31af}");
  Assert.equal(Ci.imgIRequest.number, "{db0a945c-3883-424a-98d0-2ee0523b0255}");
  Assert.equal(Ci.imgICache.number, "{bfdf23ff-378e-402e-8a6c-840f0c82b6c3}");
  Assert.equal(Ci.imgILoader.number, "{e61377d2-910e-4c65-a64b-428d150e1fd1}");
  Assert.equal(Ci.imgITools.number, "{4c2383a4-931c-484d-8c4a-973590f66e3f}");
  Assert.equal(Ci.imgIEncoder.number, "{4baa2d6e-fee7-42df-ae3f-5fbebc0c267c}");
  Assert.equal(
    Ci.imgINotificationObserver.number,
    "{03da5641-a333-454a-a859-036d0bb683b7}"
  );
  Assert.equal(Ci.nsIMozIconURI.number, "{f8fe5ef2-5f2b-43f3-857d-5b64d192c427}");
  for (let name of [
    "imgIContainer",
    "imgIRequest",
    "imgICache",
    "imgILoader",
    "imgITools",
    "imgIEncoder",
    "imgINotificationObserver",
    "nsIMozIconURI",
  ]) {
    Assert.ok(Ci[name + "153"], name + "153 exists");
  }
  // 52 flag values, and the later ones on the twin.
  Assert.equal(Ci.imgIContainer.FLAG_BYPASS_SURFACE_CACHE, 0x100);
  Assert.equal(Ci.imgIContainer153.FLAG_BYPASS_SURFACE_CACHE, 0x80);
  Assert.equal(Ci.imgIRequest.CORS_NONE, 1);
});

add_task(function test_tools_and_container() {
  let tools = Cc["@mozilla.org/image/tools;1"].getService(Ci.imgITools);
  Assert.ok(tools instanceof Ci.imgITools153);
  // 52 decodeImage takes a stream.
  let container = tools.decodeImage(loadImage1(), "image/png");
  Assert.ok(container instanceof Ci.imgIContainer);
  Assert.ok(container instanceof Ci.imgIContainer153);
  // image1.png is 64x64.
  Assert.equal(container.width, 64);
  Assert.equal(container.height, 64);
  Assert.equal(container.type, Ci.imgIContainer.TYPE_RASTER);
  // The deprecated inout form.
  let out = { value: null };
  tools.decodeImageData(loadImage1(), "image/png", out);
  Assert.equal(out.value.width, 64);

  let stream = tools.encodeImage(container, "image/png");
  Assert.ok(stream.available() > 0);

  let observer = tools.createScriptedObserver({});
  Assert.ok(observer instanceof Ci.imgINotificationObserver);
  Assert.ok(observer instanceof Ci.imgINotificationObserver153);
});

add_task(function test_cache_and_loader() {
  let tools = Cc["@mozilla.org/image/tools;1"].getService(Ci.imgITools);
  let cache = tools.getImgCacheForDocument(null);
  Assert.ok(cache instanceof Ci.imgICache);
  Assert.ok(cache instanceof Ci.imgICache153);
  // 52 clearCache takes a boolean.
  cache.clearCache(false);
  cache.clearCache(true);
  let loader = tools.getImgLoaderForDocument(null);
  Assert.ok(loader instanceof Ci.imgILoader);
  Assert.ok(loader instanceof Ci.imgILoader153);
  Assert.equal(typeof loader.loadImageXPCOM, "function");
  Assert.equal(typeof loader.loadImageXPCOM153, "function");
});

add_task(async function test_request_52() {
  let tools = Cc["@mozilla.org/image/tools;1"].getService(Ci.imgITools);
  let loader = tools.getImgLoaderForDocument(null);
  let uri = NetUtil.newURI(do_get_file("image1.png"));
  let principal = Services.scriptSecurityManager.getSystemPrincipal();
  let done;
  let loaded = new Promise(resolve => (done = resolve));
  let observer = tools.createScriptedObserver({
    loadComplete: done,
  });
  // The 52 form: referrer URI and policy string, an nsISupports context.
  let request = loader.loadImageXPCOM(
    uri,
    null,
    null,
    "",
    principal,
    null,
    observer,
    null,
    0,
    null
  );
  await loaded;
  Assert.ok(request instanceof Ci.imgIRequest);
  Assert.ok(request instanceof Ci.imgIRequest153);
  Assert.equal(request.currentURI.spec, uri.spec);
  Assert.equal(request.CORSMode, Ci.imgIRequest.CORS_NONE);
  Assert.equal(request.image.width, 64);
  request.startDecoding();
  request.cancelAndForgetObserver(Cr.NS_BINDING_ABORTED);
});

add_task(function test_icon_uri_52() {
  let uri = Services.io
    .newURI("moz-icon://.html?size=32")
    .QueryInterface(Ci.nsIMozIconURI);
  Assert.ok(uri instanceof Ci.nsIMozIconURI153);
  Assert.equal(uri.imageSize, 32);
  Assert.equal(uri.iconSize, "");
  Assert.equal(uri.iconState, "");
});

add_task(function test_encoder_52() {
  let encoder = Cc["@mozilla.org/image/encoder;2?type=image/png"].createInstance(
    Ci.imgIEncoder
  );
  Assert.ok(encoder instanceof Ci.imgIEncoder153);
  // 52 initFromData has no randomization key.
  let pixels = [255, 0, 0, 255];
  encoder.initFromData(
    pixels,
    pixels.length,
    1,
    1,
    4,
    Ci.imgIEncoder.INPUT_FORMAT_RGBA,
    ""
  );
  Assert.ok(encoder.available() > 0);
});
