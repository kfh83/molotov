// nsIHttpServer and nsIHttpResponse are declared as in Firefox 52. The later
// declarations live on as nsIHttpServer153 (start_ipv6, start_dualStack and
// registerFile153 with an optional handler) and nsIHttpResponse153 (setHeader
// with an optional merge flag), implemented by the same httpd.sys.mjs objects.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

function get(url) {
  return new Promise(resolve => {
    let chan = NetUtil.newChannel({ uri: url, loadUsingSystemPrincipal: true });
    chan.QueryInterface(Ci.nsIChannel153).asyncOpen153(
      new ChannelListener((request, data) => resolve([request, data]), null)
    );
  });
}

add_task(async function test_nsIHttpServer_52() {
  Assert.equal(
    Ci.nsIHttpServer.number,
    "{cea8812e-faa6-4013-9396-f9936cbb74ec}"
  );
  Assert.equal(
    Ci.nsIHttpResponse.number,
    "{1acd16c2-dc59-42fa-9160-4f26c43c1c21}"
  );
  Assert.notEqual(Ci.nsIHttpServer153.number, Ci.nsIHttpServer.number);
  Assert.notEqual(Ci.nsIHttpResponse153.number, Ci.nsIHttpResponse.number);

  let server = new HttpServer();
  Assert.ok(server.QueryInterface(Ci.nsIHttpServer));
  Assert.ok(server.QueryInterface(Ci.nsIHttpServer153));
  Assert.equal(typeof server.registerFile153, "function");
  Assert.equal(typeof server.start_ipv6, "function");

  let file = do_get_file("test_nsIHttpServer_52.js");
  // 52 registerFile takes the path and the file only.
  server.registerFile("/52.js", file);
  // 153 registerFile153 takes an optional handler as well.
  let handled = false;
  server.registerFile153("/153.js", file, (request, response) => {
    handled = true;
    response.setHeader("X-153", "yes");
  });

  let responses = [];
  server.registerPathHandler("/headers", (request, response) => {
    responses.push(response);
    Assert.ok(response.QueryInterface(Ci.nsIHttpResponse));
    Assert.ok(response.QueryInterface(Ci.nsIHttpResponse153));
    // 52 setHeader requires the merge flag; 153 makes it optional.
    response.setHeader("X-Test", "a", false);
    response.setHeader("X-Test", "b", true);
    response.setHeader("Content-Type", "text/plain");
    response.write("ok");
  });

  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));
  let base = "http://localhost:" + server.identity.primaryPort;

  let [request, data] = await get(base + "/52.js");
  Assert.equal(request.QueryInterface(Ci.nsIHttpChannel).responseStatus, 200);
  Assert.ok(data.includes("test_nsIHttpServer_52"));

  [request, data] = await get(base + "/153.js");
  Assert.ok(handled);
  Assert.equal(
    request.QueryInterface(Ci.nsIHttpChannel).getResponseHeader("X-153"),
    "yes"
  );

  [request, data] = await get(base + "/headers");
  Assert.equal(responses.length, 1);
  Assert.equal(data, "ok");
  Assert.equal(
    request.QueryInterface(Ci.nsIHttpChannel).getResponseHeader("X-Test"),
    "a,b"
  );
});
