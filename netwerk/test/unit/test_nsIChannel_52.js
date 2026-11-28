// The request, channel, listener, observer and progress sink interfaces are
// declared as in Firefox 52; later declarations live on the nsI*153 twins,
// which the same objects implement.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

const IIDS_52 = {
  nsIRequest: "{ef6bfbd2-fd46-48d8-96b7-9f8f0fd387fe}",
  nsIChannel: "{2c389865-23db-4aa7-9fe5-60cc7b00697e}",
  nsIRequestObserver: "{fd91e2e0-1481-11d3-9333-00104ba0fd40}",
  nsIStreamListener: "{3b4c8a77-76ba-4610-b316-678c73a3b88c}",
  nsIProgressEventSink: "{87d55fba-cb7e-4f38-84c1-5c6c2b2a55e9}",
  nsIChannelEventSink: "{0197720d-37ed-4e75-8956-d0d296e4d8a6}",
  nsIStreamListenerTee: "{62b27fc1-6e8c-4225-8ad0-b9d44252973a}",
  nsITraceableChannel: "{68167b0b-ef34-4d79-a09a-8045f7c5140e}",
  nsIMultiPartChannel: "{4fefb490-5567-11e5-a837-0800200c9a66}",
};

const HTTP_BODY = "http body for the 52 channel test";
const FILE_BODY = "file body for the 52 channel test\n";

let server;
let fileURL;

function readCount(stream, count) {
  const sis = Cc["@mozilla.org/scriptableinputstream;1"].createInstance(
    Ci.nsIScriptableInputStream
  );
  sis.init(stream);
  return sis.read(count);
}

function readAll(stream) {
  let result = "";
  let avail;
  while ((avail = stream.available()) > 0) {
    result += readCount(stream, avail);
  }
  stream.close();
  return result;
}

function unwrap(object) {
  return object && (object.wrappedJSObject ?? object);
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

function fileChannel() {
  return NetUtil.newChannel({ uri: fileURL, loadUsingSystemPrincipal: true });
}

// A listener written against the 52 interfaces: every notification carries
// the context given to asyncOpen.
function makeListener52() {
  const result = { data: "", contexts: [], starts: 0, status: null };
  result.done = new Promise(resolve => {
    result.listener = {
      QueryInterface: ChromeUtils.generateQI([
        "nsIStreamListener",
        "nsIRequestObserver",
      ]),
      onStartRequest(request, context) {
        result.starts++;
        result.contexts.push(context);
        result.request = request;
      },
      onDataAvailable(request, context, stream, offset, count) {
        result.contexts.push(context);
        result.data += readCount(stream, count);
      },
      onStopRequest(request, context, status) {
        result.contexts.push(context);
        result.status = status;
        resolve(result);
      },
    };
  });
  return result;
}

// A listener written against the 153 interfaces.
function makeListener153(onStart) {
  const result = { data: "", starts: 0, status: null };
  result.done = new Promise(resolve => {
    result.listener = {
      QueryInterface: ChromeUtils.generateQI([
        "nsIStreamListener153",
        "nsIRequestObserver153",
      ]),
      onStartRequest153(request) {
        result.starts++;
        if (onStart) {
          onStart(request);
        }
      },
      onDataAvailable153(request, stream, offset, count) {
        result.data += readCount(stream, count);
      },
      onStopRequest153(request, status) {
        result.status = status;
        resolve(result);
      },
    };
  });
  return result;
}

function assertContexts(result, expected) {
  Assert.greater(result.contexts.length, 2);
  for (const context of result.contexts) {
    Assert.equal(unwrap(context), expected);
  }
}

add_setup(async function () {
  server = new HttpServer();
  server.registerPathHandler("/body", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.write(HTTP_BODY);
  });
  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));

  const path = PathUtils.join(PathUtils.tempDir, "test_nsIChannel_52.txt");
  await IOUtils.writeUTF8(path, FILE_BODY);
  registerCleanupFunction(() => IOUtils.remove(path));
  fileURL = PathUtils.toFileURI(path);
});

add_task(function test_iids_and_constants() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }

  // Load flags both declarations share live on nsIRequest only.
  Assert.equal(Ci.nsIRequest.LOAD_BYPASS_CACHE, 1 << 9);
  Assert.equal(Ci.nsIRequest.LOAD_ANONYMOUS, 1 << 14);
  Assert.equal(Ci.nsIRequest153.LOAD_BYPASS_CACHE, undefined);
  for (const name of [
    "LOAD_HTML_OBJECT_DATA",
    "LOAD_DOCUMENT_NEEDS_COOKIE",
    "LOAD_TRR_MASK",
    "LOAD_TRR_DISABLED_MODE",
    "LOAD_ANONYMOUS_ALLOW_CLIENT_CERT",
    "TRR_DEFAULT_MODE",
    "TRR_DISABLED_MODE",
  ]) {
    Assert.equal(Ci.nsIRequest[name], undefined, name);
    Assert.equal(typeof Ci.nsIRequest153[name], "number", name);
  }

  // 52 meaning of bit 22 is LOAD_CLASSIFY_URI.
  Assert.equal(Ci.nsIChannel.LOAD_CLASSIFY_URI, 1 << 22);
  Assert.equal(Ci.nsIChannel.LOAD_DOCUMENT_URI, 1 << 16);
  Assert.equal(Ci.nsIChannel.LOAD_BYPASS_URL_CLASSIFIER, undefined);
  Assert.equal(Ci.nsIChannel.DISPOSITION_FORCE_INLINE, undefined);
  Assert.equal(Ci.nsIChannel153.LOAD_BYPASS_URL_CLASSIFIER, 1 << 22);
  Assert.equal(Ci.nsIChannel153.DISPOSITION_FORCE_INLINE, 2);

  Assert.equal(Ci.nsIChannelEventSink.REDIRECT_AUTH_RETRY, undefined);
  Assert.equal(Ci.nsIChannelEventSink.REDIRECT_INTERNAL, 1 << 2);
  Assert.equal(typeof Ci.nsIChannelEventSink153.REDIRECT_AUTH_RETRY, "number");
});

add_task(function test_channel_shape() {
  const chan = httpChannel("/body");
  for (const name of [
    "asyncOpen153",
    "securityInfo153",
    "loadInfo153",
    "isDocument",
    "canceled",
    "cancelWithReason",
    "canceledReason",
    "getTRRMode",
    "setTRRMode",
  ]) {
    Assert.ok(!(name in chan), name);
  }
  for (const name of ["open", "open2", "asyncOpen", "asyncOpen2"]) {
    Assert.equal(typeof chan[name], "function", name);
  }
  Assert.ok("securityInfo" in chan);
  Assert.equal(chan.securityInfo, null);
  Assert.ok(chan.loadInfo instanceof Ci.nsILoadInfo);

  const chan153 = chan.QueryInterface(Ci.nsIChannel153);
  Assert.equal(typeof chan153.asyncOpen153, "function");
  Assert.equal(chan153.securityInfo153, null);
  Assert.ok(!chan153.isDocument);
  Assert.ok(!chan153.canceled);
  Assert.equal(chan153.loadInfo153, chan.loadInfo);

  Assert.equal(chan153.getTRRMode(), Ci.nsIRequest153.TRR_DEFAULT_MODE);
  chan153.setTRRMode(Ci.nsIRequest153.TRR_DISABLED_MODE);
  Assert.equal(chan153.getTRRMode(), Ci.nsIRequest153.TRR_DISABLED_MODE);
  Assert.equal(
    chan.loadFlags & Ci.nsIRequest153.LOAD_TRR_MASK,
    Ci.nsIRequest153.LOAD_TRR_DISABLED_MODE
  );
  chan.loadFlags |= Ci.nsIRequest.LOAD_BYPASS_CACHE;
  Assert.ok(chan153.loadFlags & Ci.nsIRequest.LOAD_BYPASS_CACHE);
});

add_task(async function test_http_asyncOpen_52() {
  const context = { name: "http context" };
  const result = makeListener52();
  const chan = httpChannel("/body");
  chan.asyncOpen(result.listener, context);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.starts, 1);
  Assert.equal(result.data, HTTP_BODY);
  assertContexts(result, context);
  Assert.ok(result.request instanceof Ci.nsIChannel);
  Assert.ok(result.request.QueryInterface(Ci.nsIChannel153));
});

add_task(async function test_http_asyncOpen2_52() {
  const result = makeListener52();
  httpChannel("/body").asyncOpen2(result.listener);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, HTTP_BODY);
  assertContexts(result, null);
});

add_task(async function test_http_asyncOpen153() {
  const result = makeListener153();
  const chan = httpChannel("/body").QueryInterface(Ci.nsIChannel153);
  chan.asyncOpen153(result.listener);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.starts, 1);
  Assert.equal(result.data, HTTP_BODY);
});

add_task(async function test_http_cancelWithReason() {
  const result = makeListener153(request =>
    request
      .QueryInterface(Ci.nsIRequest153)
      .cancelWithReason(Cr.NS_BINDING_ABORTED, "test_nsIChannel_52")
  );
  const chan = httpChannel("/body").QueryInterface(Ci.nsIChannel153);
  chan.asyncOpen153(result.listener);
  await result.done;
  Assert.equal(result.status, Cr.NS_BINDING_ABORTED);
  Assert.ok(chan.canceled);
  Assert.equal(chan.canceledReason, "test_nsIChannel_52");
});

add_task(async function test_file_asyncOpen_52() {
  const context = { name: "file context" };
  const result = makeListener52();
  const chan = fileChannel();
  Assert.ok(!("asyncOpen153" in chan));
  chan.asyncOpen(result.listener, context);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, FILE_BODY);
  assertContexts(result, context);
});

add_task(async function test_file_asyncOpen2_52() {
  const result = makeListener52();
  fileChannel().asyncOpen2(result.listener);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, FILE_BODY);
  assertContexts(result, null);
});

add_task(async function test_file_asyncOpen153() {
  const result = makeListener153();
  fileChannel().QueryInterface(Ci.nsIChannel153).asyncOpen153(result.listener);
  await result.done;
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, FILE_BODY);
});

add_task(function test_file_open2() {
  const chan = fileChannel();
  Assert.equal(readAll(chan.open2()), FILE_BODY);
  Assert.equal(readAll(fileChannel().open()), FILE_BODY);
});

function makeSink52() {
  const sink = {
    statuses: [],
    progress: [],
    QueryInterface: ChromeUtils.generateQI([
      "nsIInterfaceRequestor",
      "nsIProgressEventSink",
    ]),
    getInterface(iid) {
      return this.QueryInterface(iid);
    },
    onProgress(request, context, current, max) {
      Assert.equal(context, null);
      this.progress.push([current, max]);
    },
    onStatus(request, context, status) {
      Assert.equal(context, null);
      this.statuses.push(status);
    },
  };
  return sink;
}

add_task(async function test_file_progress_sink_52() {
  const sink = makeSink52();
  const chan = fileChannel();
  chan.notificationCallbacks = sink;
  const result = makeListener52();
  chan.asyncOpen(result.listener, null);
  await result.done;
  Assert.equal(result.data, FILE_BODY);
  Assert.greater(sink.progress.length, 0);
  Assert.equal(sink.progress.at(-1)[0], FILE_BODY.length);
});

add_task(async function test_http_progress_sink_52() {
  const sink = makeSink52();
  const chan = httpChannel("/body");
  chan.notificationCallbacks = sink;
  const result = makeListener52();
  chan.asyncOpen(result.listener, null);
  await result.done;
  Assert.equal(result.data, HTTP_BODY);
  Assert.greater(sink.progress.length, 0);
  Assert.greater(sink.statuses.length, 0);
  // 153 socket statuses (0x4b00xx) reach 52 sinks with their 52 values.
  for (const status of sink.statuses) {
    Assert.equal(status >>> 16, 0x804b, status.toString(16));
  }
  Assert.ok(sink.statuses.includes(Ci.nsISocketTransport.STATUS_RECEIVING_FROM));
  Assert.equal(Ci.nsISocketTransport.STATUS_RECEIVING_FROM, 0x804b0006);
  Assert.equal(Ci.nsITransport.STATUS_READING, 0x804b0008);
});

add_task(async function test_progress_sink_153() {
  let progressed = false;
  const sink = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIInterfaceRequestor",
      "nsIProgressEventSink153",
    ]),
    getInterface(iid) {
      return this.QueryInterface(iid);
    },
    onProgress153(request, current) {
      progressed = current > 0;
    },
    onStatus153() {},
  };
  const chan = fileChannel();
  chan.notificationCallbacks = sink;
  const result = makeListener153();
  chan.QueryInterface(Ci.nsIChannel153).asyncOpen153(result.listener);
  await result.done;
  Assert.ok(progressed);
});

add_task(async function test_traceable_setNewListener_52() {
  const original = makeListener52();
  const context = { name: "traced context" };
  const traced = { data: "", old: null };
  const tracer = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIStreamListener",
      "nsIRequestObserver",
    ]),
    onStartRequest(request, ctx) {
      traced.started = true;
      traced.old.onStartRequest(request, ctx);
    },
    onDataAvailable(request, ctx, stream, offset, count) {
      const data = readCount(stream, count);
      traced.data += data;
      const copy = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
        Ci.nsIStringInputStream
      );
      copy.setData(data, data.length);
      traced.old.onDataAvailable(request, ctx, copy, offset, count);
    },
    onStopRequest(request, ctx, status) {
      traced.status = status;
      traced.old.onStopRequest(request, ctx, status);
    },
  };

  const chan = httpChannel("/body");
  const topic = "http-on-examine-response";
  const observer = {
    observe(subject) {
      if (unwrap(subject) != unwrap(chan)) {
        return;
      }
      Services.obs.removeObserver(observer, topic);
      const traceable = subject.QueryInterface(Ci.nsITraceableChannel);
      Assert.ok(!("setNewListener153" in traceable));
      traced.old = traceable.setNewListener(tracer);
      Assert.equal(typeof traced.old.onStopRequest, "function");
      Assert.equal(typeof traced.old.onStartRequest, "function");
      Assert.equal(typeof traced.old.onDataAvailable, "function");
      Assert.ok(
        traceable.QueryInterface(Ci.nsITraceableChannel153).setNewListener153
      );
    },
  };
  Services.obs.addObserver(observer, topic);
  chan.asyncOpen(original.listener, context);
  await original.done;
  Assert.ok(traced.started);
  Assert.equal(traced.data, HTTP_BODY);
  Assert.ok(Components.isSuccessCode(traced.status));
  Assert.equal(original.data, HTTP_BODY);
  Assert.ok(Components.isSuccessCode(original.status));
});

add_task(async function test_stream_listener_tee_52() {
  const tee = Cc["@mozilla.org/network/stream-listener-tee;1"].createInstance(
    Ci.nsIStreamListenerTee
  );
  Assert.ok(!("init153" in tee));
  Assert.ok(!("initAsync153" in tee));
  Assert.ok(!("onStartRequest153" in tee));
  Assert.equal(typeof tee.initAsync, "function");

  const storage = Cc["@mozilla.org/storagestream;1"].createInstance(
    Ci.nsIStorageStream
  );
  storage.init(1024, 0xffffffff);
  const listener = makeListener52();
  const observed = { starts: 0, stops: 0 };
  const observerDone = new Promise(resolve => {
    observed.observer = {
      QueryInterface: ChromeUtils.generateQI(["nsIRequestObserver"]),
      onStartRequest(request, context) {
        Assert.equal(context, null);
        observed.starts++;
      },
      onStopRequest(request, context, status) {
        Assert.equal(context, null);
        observed.stops++;
        observed.status = status;
        resolve();
      },
    };
  });
  tee.init(listener.listener, storage.getOutputStream(0), observed.observer);
  Assert.ok(tee.QueryInterface(Ci.nsIStreamListenerTee153).init153);

  fileChannel().asyncOpen(tee, { name: "tee context" });
  await Promise.all([listener.done, observerDone]);
  Assert.equal(listener.data, FILE_BODY);
  assertContexts(listener, null);
  Assert.equal(observed.starts, 1);
  Assert.equal(observed.stops, 1);
  Assert.ok(Components.isSuccessCode(observed.status));
  Assert.equal(readAll(storage.newInputStream(0)), FILE_BODY);
});
