// The http channel's timing, cache, class of service, encoding, upload,
// tracing and proxy interfaces are declared as in Firefox 52; later
// declarations live on the nsI*153 twins, which the channel implements too.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

const IIDS_52 = {
  nsITimedChannel: "{ca63784d-959c-4c3a-9a59-234a2a520de0}",
  nsICacheInfoChannel: "{72c34415-c6eb-48af-851f-772fa9ee5972}",
  nsICachingChannel: "{dd1d6122-5ecf-4fe4-8f0f-995e7ab3121a}",
  nsIClassOfService: "{1ccb58ec-5e07-4cf9-a30d-ac5490d23b41}",
  nsIEncodedChannel: "{29c29ce6-8ce4-45e6-8d60-36c8fa3e255b}",
  nsIUploadChannel2: "{2f712b52-19c5-4e0c-9e8f-b5c7c3b67049}",
  nsITraceableChannel: "{68167b0b-ef34-4d79-a09a-8045f7c5140e}",
  nsIProxiedChannel: "{6238f134-8c3f-4354-958f-dfd9d54a4446}",
};

// Members only the 153 twins declare, per 52 interface.
const ABSENT_153 = {
  nsITimedChannel: [
    "redirectCount153",
    "internalRedirectCount",
    "initiatorType",
    "tcpConnectEndTime",
    "secureConnectionStartTime",
    "launchServiceWorkerStartTime",
    "firstInterimResponseStartTime",
    "finalResponseHeadersStartTime",
  ],
  nsICacheInfoChannel: [
    "cacheKey153",
    "cacheTokenFetchCount",
    "hasCacheEntry",
    "getCacheEntryId",
    "preferCacheLoadOverBypass",
    "forceValidateCacheContent",
    "preferAlternativeDataType153",
    "openAlternativeOutputStream153",
  ],
  nsIClassOfService: ["incremental", "fetchPriority"],
  nsIEncodedChannel: ["hasContentDecompressed", "doApplyContentConversions153"],
  nsITraceableChannel: ["setNewListener153"],
  nsIProxiedChannel: [
    "httpProxyConnectResponseCode",
    "getHttpProxyResponseHeader",
  ],
};

const PRESENT_52 = {
  nsITimedChannel: [
    "timingEnabled",
    "redirectCount",
    "channelCreationTime",
    "asyncOpenTime",
    "domainLookupStartTime",
    "connectStartTime",
    "requestStartTime",
    "responseStartTime",
    "responseEndTime",
    "cacheReadStartTime",
    "redirectStartTime",
  ],
  nsICacheInfoChannel: [
    "cacheTokenExpirationTime",
    "cacheTokenCachedCharset",
    "isFromCache",
    "cacheKey",
    "allowStaleCacheContent",
    "preferAlternativeDataType",
    "alternativeDataType",
    "openAlternativeOutputStream",
  ],
  nsICachingChannel: [
    "cacheToken",
    "offlineCacheToken",
    "cacheOnlyMetadata",
    "pin",
    "forceCacheEntryValidFor",
  ],
  nsIClassOfService: ["classFlags", "clearClassFlags", "addClassFlags"],
  nsIEncodedChannel: [
    "contentEncodings",
    "applyConversion",
    "doApplyContentConversions",
  ],
  nsIUploadChannel2: ["explicitSetUploadStream", "uploadStreamHasHeaders"],
  nsITraceableChannel: ["setNewListener"],
  nsIProxiedChannel: ["proxyInfo"],
};

const PLAIN_BODY = "plain body for the 52 timed channel test";
const ALT_CONTENT = "alternative data written through 52";
const ALT_TYPE = "text/binary";
// gzip of "hello" (mtime 0).
const GZIP_HELLO = String.fromCharCode(
  0x1f,
  0x8b,
  0x08,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x03,
  0xcb,
  0x48,
  0xcd,
  0xc9,
  0xc9,
  0x07,
  0x00,
  0x86,
  0xa6,
  0x10,
  0x36,
  0x05,
  0x00,
  0x00,
  0x00
);

let server;
let cachedHits = 0;

function readCount(stream, count) {
  const sis = Cc["@mozilla.org/scriptableinputstream;1"].createInstance(
    Ci.nsIScriptableInputStream
  );
  sis.init(stream);
  return sis.read(count);
}

function httpChannel(path) {
  const chan = NetUtil.newChannel({
    uri: `http://localhost:${server.identity.primaryPort}${path}`,
    loadUsingSystemPrincipal: true,
  });
  chan.loadInfo.QueryInterface(
    Ci.nsILoadInfo153
  ).allowDeprecatedSystemRequests = true;
  return chan;
}

function makeListener52(hooks = {}) {
  const result = { data: "" };
  result.done = new Promise(resolve => {
    result.listener = {
      QueryInterface: ChromeUtils.generateQI([
        "nsIStreamListener",
        "nsIRequestObserver",
      ]),
      onStartRequest(request, context) {
        hooks.onStart?.(request, context);
      },
      onDataAvailable(request, context, stream, offset, count) {
        if (hooks.onData) {
          hooks.onData(request, context, stream, offset, count);
          return;
        }
        result.data += readCount(stream, count);
      },
      onStopRequest(request, context, status) {
        hooks.onStop?.(request, context, status);
        result.status = status;
        resolve(result);
      },
    };
  });
  return result;
}

async function load(chan) {
  const result = makeListener52();
  chan.asyncOpen(result.listener, null);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  return result.data;
}

add_setup(function () {
  do_get_profile();
  server = new HttpServer();
  server.registerPathHandler("/plain", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.write(PLAIN_BODY);
  });
  server.registerPathHandler("/cached", (request, response) => {
    cachedHits++;
    response.setHeader("Content-Type", "text/plain", false);
    response.setHeader("Cache-Control", "max-age=3600", false);
    response.write(PLAIN_BODY);
  });
  server.registerPathHandler("/gzip", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.setHeader("Content-Encoding", "gzip", false);
    response.bodyOutputStream.write(GZIP_HELLO, GZIP_HELLO.length);
  });
  server.registerPathHandler("/echo", (request, response) => {
    const body = request.bodyInputStream;
    const text = NetUtil.readInputStreamToString(body, body.available());
    response.setHeader("Content-Type", "text/plain", false);
    response.write(`${request.method}:${text}`);
  });
  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));
});

add_task(function test_iids_and_constants() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }

  Assert.equal(Ci.nsIClassOfService.Leader, 1 << 0);
  Assert.equal(Ci.nsIClassOfService.UrgentStart, 1 << 6);
  for (const name of ["DontThrottle", "Tail", "TailAllowed", "TailForbidden"]) {
    Assert.equal(Ci.nsIClassOfService[name], undefined, name);
    Assert.equal(typeof Ci.nsIClassOfService153[name], "number", name);
  }

  Assert.equal(Ci.nsICachingChannel.LOAD_NO_NETWORK_IO, 1 << 26);
  Assert.equal(Ci.nsICachingChannel.LOAD_CHECK_OFFLINE_CACHE, 1 << 27);
  Assert.equal(Ci.nsICachingChannel.LOAD_ONLY_FROM_CACHE, 1 << 30);
  Assert.equal(Ci.nsICachingChannel153.LOAD_ONLY_FROM_CACHE, undefined);

  for (const name of ["ASYNC", "kCacheHit"]) {
    Assert.equal(Ci.nsICacheInfoChannel[name], undefined, name);
    Assert.equal(typeof Ci.nsICacheInfoChannel153[name], "number", name);
  }
  Assert.equal(Ci.nsITimedChannel.ALLOW_ALL, undefined);
  Assert.equal(typeof Ci.nsITimedChannel153.ALLOW_ALL, "number");
});

add_task(function test_shapes_52() {
  const chan = httpChannel("/plain");
  for (const name of Object.keys(IIDS_52)) {
    chan.QueryInterface(Ci[name]);
  }
  for (const [iface, names] of Object.entries(ABSENT_153)) {
    for (const name of names) {
      Assert.ok(!(name in chan), `${iface}: ${name}`);
    }
  }
  for (const [iface, names] of Object.entries(PRESENT_52)) {
    for (const name of names) {
      Assert.ok(name in chan, `${iface}: ${name}`);
    }
  }
  for (const name of Object.keys(IIDS_52)) {
    Assert.ok(chan.QueryInterface(Ci[name + "153"]), name + "153");
  }
});

add_task(async function test_timed_channel() {
  const chan = httpChannel("/plain").QueryInterface(Ci.nsITimedChannel);
  chan.timingEnabled = true;
  Assert.ok(chan.timingEnabled);
  Assert.equal(chan.redirectCount, 0);
  Assert.equal(await load(chan), PLAIN_BODY);
  Assert.greater(chan.channelCreationTime, 0);
  Assert.greater(chan.asyncOpenTime, 0);
  Assert.greater(chan.requestStartTime, 0);
  Assert.greaterOrEqual(chan.responseStartTime, chan.requestStartTime);
  Assert.greaterOrEqual(chan.responseEndTime, chan.responseStartTime);

  const timed153 = chan.QueryInterface(Ci.nsITimedChannel153);
  Assert.equal(timed153.redirectCount153, 0);
  Assert.equal(timed153.internalRedirectCount, 0);
  Assert.equal(timed153.asyncOpenTime, chan.asyncOpenTime);
});

add_task(function test_class_of_service() {
  const cos = httpChannel("/plain").QueryInterface(Ci.nsIClassOfService);
  cos.classFlags = Ci.nsIClassOfService.Leader;
  cos.addClassFlags(Ci.nsIClassOfService.Unblocked);
  Assert.equal(
    cos.classFlags,
    Ci.nsIClassOfService.Leader | Ci.nsIClassOfService.Unblocked
  );
  cos.clearClassFlags(Ci.nsIClassOfService.Leader);
  Assert.equal(cos.classFlags, Ci.nsIClassOfService.Unblocked);

  const cos153 = cos.QueryInterface(Ci.nsIClassOfService153);
  cos153.addClassFlags(Ci.nsIClassOfService153.Tail);
  Assert.ok(cos.classFlags & Ci.nsIClassOfService153.Tail);
  cos153.incremental = true;
  Assert.ok(cos153.incremental);
  Assert.equal(typeof cos153.fetchPriority, "number");
});

add_task(function test_cache_key() {
  const chan = httpChannel("/plain").QueryInterface(Ci.nsICacheInfoChannel);
  const key = chan.cacheKey.QueryInterface(Ci.nsISupportsPRUint32);
  Assert.equal(key.data, 0);
  const newKey = Cc["@mozilla.org/supports-PRUint32;1"].createInstance(
    Ci.nsISupportsPRUint32
  );
  newKey.data = 7;
  chan.cacheKey = newKey;
  Assert.equal(chan.cacheKey.QueryInterface(Ci.nsISupportsPRUint32).data, 7);
  Assert.equal(chan.QueryInterface(Ci.nsICacheInfoChannel153).cacheKey153, 7);
});

// isFromCache answers only while the channel is pending, as in 52.
async function loadNotingFromCache(chan) {
  let fromCache;
  const result = makeListener52({
    onStart(request) {
      fromCache = request.QueryInterface(Ci.nsICacheInfoChannel).isFromCache();
    },
  });
  chan.asyncOpen(result.listener, null);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.throws(() => chan.isFromCache(), /NS_ERROR_NOT_AVAILABLE/);
  return { data: result.data, fromCache };
}

add_task(async function test_alternative_data_52() {
  const first = httpChannel("/cached").QueryInterface(Ci.nsICacheInfoChannel);
  first.preferAlternativeDataType(ALT_TYPE);
  const firstLoad = await loadNotingFromCache(first);
  Assert.equal(firstLoad.data, PLAIN_BODY);
  Assert.ok(!firstLoad.fromCache);
  Assert.equal(first.alternativeDataType, "");
  Assert.equal(cachedHits, 1);

  const out = first.openAlternativeOutputStream(ALT_TYPE);
  out.write(ALT_CONTENT, ALT_CONTENT.length);
  out.close();

  // Release and flush the entry so the next load reads the alt data.
  Cu.forceGC();
  await new Promise(resolve =>
    Services.cache2.QueryInterface(Ci.nsICacheTesting).flush({
      observe: resolve,
    })
  );

  const second = httpChannel("/cached").QueryInterface(
    Ci.nsICacheInfoChannel
  );
  second.preferAlternativeDataType(ALT_TYPE);
  const secondLoad = await loadNotingFromCache(second);
  Assert.equal(secondLoad.data, ALT_CONTENT);
  Assert.ok(secondLoad.fromCache);
  Assert.equal(second.alternativeDataType, ALT_TYPE);
  Assert.equal(cachedHits, 1);
});

add_task(function test_caching_channel() {
  const chan = httpChannel("/plain").QueryInterface(Ci.nsICachingChannel);
  Assert.ok(!chan.cacheOnlyMetadata);
  chan.cacheOnlyMetadata = true;
  Assert.ok(chan.cacheOnlyMetadata);
  Assert.throws(() => chan.offlineCacheToken, /NS_ERROR_NOT_AVAILABLE/);
  Assert.equal(chan.QueryInterface(Ci.nsICachingChannel153).pin, false);
});

add_task(async function test_encoded_channel_52() {
  const inner = makeListener52();
  let converter = null;
  const chan = httpChannel("/gzip").QueryInterface(Ci.nsIEncodedChannel);
  Assert.ok(chan.applyConversion);
  chan.applyConversion = false;
  const outer = makeListener52({
    onStart(request) {
      const encoded = request.QueryInterface(Ci.nsIEncodedChannel);
      // 52 reports encodings as converter types (gzip: application/x-gzip).
      Assert.equal(
        encoded.contentEncodings.getNext(),
        "application/x-gzip"
      );
      encoded.applyConversion = true;
      const result = {};
      encoded.doApplyContentConversions(inner.listener, result, null);
      converter = result.value;
      Assert.ok(converter);
      // The channel applies conversions itself after onStartRequest when
      // applyConversion is set; this listener decodes, so turn it back off.
      encoded.applyConversion = false;
      converter.onStartRequest(request, null);
    },
    onData(request, context, stream, offset, count) {
      converter.onDataAvailable(request, null, stream, offset, count);
    },
    onStop(request, context, status) {
      converter.onStopRequest(request, null, status);
    },
  });
  chan.asyncOpen(outer.listener, null);
  await Promise.all([outer.done, inner.done]);
  Assert.equal(inner.data, "hello");
  Assert.equal(
    typeof chan.QueryInterface(Ci.nsIEncodedChannel153).hasContentDecompressed,
    "boolean"
  );
});

add_task(async function test_encoded_channel_applies_conversion() {
  const chan = httpChannel("/gzip");
  Assert.equal(await load(chan), "hello");
});

add_task(async function test_upload_channel2() {
  const chan = httpChannel("/echo").QueryInterface(Ci.nsIUploadChannel2);
  const body = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream
  );
  body.setData("payload", -1);
  chan.explicitSetUploadStream(body, "text/plain", -1, "POST", false);
  Assert.ok(!chan.uploadStreamHasHeaders);
  Assert.equal(await load(chan), "POST:payload");
  Assert.ok(!chan.QueryInterface(Ci.nsIUploadChannel2153).uploadStreamHasHeaders);
});

add_task(async function test_proxied_channel() {
  const chan = httpChannel("/plain").QueryInterface(Ci.nsIProxiedChannel);
  Assert.equal(await load(chan), PLAIN_BODY);
  const proxyInfo = chan.proxyInfo;
  const proxied153 = chan.QueryInterface(Ci.nsIProxiedChannel153);
  Assert.equal(proxied153.proxyInfo, proxyInfo);
  Assert.equal(typeof proxied153.httpProxyConnectResponseCode, "number");
});
