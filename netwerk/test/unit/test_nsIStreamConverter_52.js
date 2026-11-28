/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The 52 stream converter family (nsIStreamConverter, nsIStreamConverterService,
// mozITXTToHTMLConv, nsIDirIndex, nsIDirIndexListener, nsIDirIndexParser) and
// their 153 twins.

function stringStream(str) {
  let s = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream153
  );
  s.setByteStringData(str);
  return s;
}

add_task(function test_iids() {
  equal(Ci.nsIStreamConverter.number, "{0b6e2c69-5cf5-48b0-9dfd-c95950e2cc7b}");
  equal(
    Ci.nsIStreamConverterService.number,
    "{f2b1ab53-f0bd-4adb-9365-e59b1701a258}"
  );
  equal(Ci.mozITXTToHTMLConv.number, "{77c0e42a-1dd2-11b2-8ebf-edc6606f2f4b}");
  equal(Ci.nsIDirIndex.number, "{23bbabd0-1dd2-11b2-86b7-aad68ae7d7e0}");
  equal(Ci.nsIDirIndexListener.number, "{fae4e9a8-1dd1-11b2-b53c-8f3aa1bbf8f5}");
  equal(Ci.nsIDirIndexParser.number, "{38e3066c-1dd2-11b2-9b59-8be515c1ee3f}");

  for (let name of [
    "nsIStreamConverter153",
    "nsIStreamConverterService153",
    "mozITXTToHTMLConv153",
    "nsIDirIndex153",
    "nsIDirIndexListener153",
    "nsIDirIndexParser153",
  ]) {
    ok(Ci[name], name + " exists");
    notEqual(Ci[name].number, Ci[name.replace(/153$/, "")].number);
  }

  // Constants are declared on both twins.
  equal(Ci.nsIDirIndex.TYPE_SYMLINK, 3);
  equal(Ci.nsIDirIndex153.TYPE_SYMLINK, 3);
});

add_task(function test_txttohtmlconv() {
  let conv52 = Cc["@mozilla.org/txttohtmlconv;1"].createInstance(
    Ci.mozITXTToHTMLConv
  );
  ok("scanTXT" in conv52, "52 scanTXT");
  ok("scanHTML" in conv52, "52 scanHTML");
  ok(!("scanTXT153" in conv52), "no scanTXT153 on a fresh 52 wrapper");
  ok(!("getConvertedType" in conv52), "no getConvertedType on 52 wrapper");
  ok(!("maybeRetarget" in conv52), "no maybeRetarget on 52 wrapper");
  equal(
    conv52.scanTXT("a < b", Ci.mozITXTToHTMLConv.kEntities),
    "a &lt; b",
    "52 wstring scanTXT"
  );
  equal(
    conv52.scanHTML("<b>x</b>", Ci.mozITXTToHTMLConv.kEntities),
    "<b>x</b>",
    "52 wstring scanHTML"
  );

  let conv153 = conv52.QueryInterface(Ci.mozITXTToHTMLConv153);
  ok(
    conv153
      .scanTXT153("http://example.com/", Ci.mozITXTToHTMLConv153.kURLs)
      .includes('href="http://example.com/"')
  );
  equal(conv153.scanHTML153("a", 0), "a");
});

add_task(function test_service_twins() {
  // A fresh instance, so no earlier code reached it through the 153 twin.
  let scs52 = Cc["@mozilla.org/streamConverters;1"].createInstance(
    Ci.nsIStreamConverterService
  );
  ok(!("convertedType" in scs52), "no convertedType on the 52 service");
  ok(!("asyncConvertData153" in scs52));
  ok(scs52.canConvert("uncompressed", "gzip"));
  let scs153 = scs52.QueryInterface(Ci.nsIStreamConverterService153);
  ok("convertedType" in scs153);
  ok("asyncConvertData153" in scs153);
});

function gunzip153(data) {
  return new Promise(resolve => {
    let scs = Cc["@mozilla.org/streamConverters;1"].getService(
      Ci.nsIStreamConverterService153
    );
    let parts = [];
    let listener = {
      QueryInterface: ChromeUtils.generateQI(["nsIStreamListener153"]),
      onStartRequest153() {},
      onDataAvailable153(request, stream, offset, count) {
        parts.push(NetUtil.readInputStreamToString(stream, count));
      },
      onStopRequest153() {
        resolve(parts.join(""));
      },
    };
    let conv = scs.asyncConvertData153("gzip", "uncompressed", listener, null);
    conv.onStartRequest153(null);
    conv.onDataAvailable153(null, stringStream(data), 0, data.length);
    conv.onStopRequest153(null, Cr.NS_OK);
  });
}

add_task(async function test_52_async_convert_keeps_context() {
  let scs = Cc["@mozilla.org/streamConverters;1"].getService(
    Ci.nsIStreamConverterService
  );
  let ctxt = Cc["@mozilla.org/supports-string;1"].createInstance(
    Ci.nsISupportsString
  );
  ctxt.data = "context";
  let seen = [];
  let gz = [];
  let done;
  let finished = new Promise(r => (done = r));
  // A 52-shaped JS listener: every callback receives the context.
  let listener = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIStreamListener",
      "nsIRequestObserver",
    ]),
    onStartRequest(request, context) {
      seen.push(context);
    },
    onDataAvailable(request, context, stream, offset, count) {
      seen.push(context);
      gz.push(NetUtil.readInputStreamToString(stream, count));
    },
    onStopRequest(request, context, status) {
      seen.push(context);
      equal(status, Cr.NS_OK);
      done();
    },
  };
  let conv = scs.asyncConvertData("uncompressed", "gzip", listener, ctxt);
  ok(conv instanceof Ci.nsIStreamListener, "52 listener returned");
  const text = "hello hello hello hello";
  conv.onStartRequest(null, ctxt);
  conv.onDataAvailable(null, ctxt, stringStream(text), 0, text.length);
  conv.onStopRequest(null, ctxt, Cr.NS_OK);
  await finished;
  ok(seen.length >= 3);
  for (let c of seen) {
    equal(c.QueryInterface(Ci.nsISupportsString).data, "context");
  }
  equal(await gunzip153(gz.join("")), text);
});

add_task(async function test_converter_twins() {
  let conv = Cc[
    "@mozilla.org/streamconv;1?from=uncompressed&to=gzip"
  ].createInstance(Ci.nsIStreamConverter);
  ok(!("getConvertedType" in conv), "52 converter lacks getConvertedType");
  ok(!("maybeRetarget" in conv), "52 converter lacks maybeRetarget");
  ok("asyncConvertData" in conv);
  ok(conv instanceof Ci.nsIStreamConverter153);
  ok("maybeRetarget" in conv.QueryInterface(Ci.nsIStreamConverter153));
});

// The http-index-format converter is a 52 nsIDirIndexListener of the 52
// parser: "101:" information lines reach onInformationAvailable.
add_task(async function test_dir_index_information_line() {
  let index =
    "101: Some%20info\n" +
    "200: filename content-length last-modified file-type\n" +
    "201: foo.txt 3 Thu,%201%20Jan%201970%2000:00:00 FILE\n";
  let chan = NetUtil.newChannel({
    uri: "data:application/http-index-format," + encodeURIComponent(index),
    loadUsingSystemPrincipal: true,
  });
  let scs = Cc["@mozilla.org/streamConverters;1"].getService(
    Ci.nsIStreamConverterService153
  );
  let html = "";
  let done;
  let finished = new Promise(r => (done = r));
  let listener = {
    QueryInterface: ChromeUtils.generateQI(["nsIStreamListener153"]),
    onStartRequest153() {},
    onDataAvailable153(request, stream, offset, count) {
      html += NetUtil.readInputStreamToString(stream, count);
    },
    onStopRequest153() {
      done();
    },
  };
  let conv = scs.asyncConvertData153(
    "application/http-index-format",
    "text/html",
    listener,
    null
  );
  ok(conv instanceof Ci.nsIDirIndexListener, "52 dir index listener");
  ok(conv instanceof Ci.nsIDirIndexListener153, "153 dir index listener");
  conv.onStartRequest153(chan);
  conv.onDataAvailable153(chan, stringStream(index), 0, index.length);
  conv.onStopRequest153(chan, Cr.NS_OK);
  await finished;
  ok(html.includes("Some info"), "information line rendered");
  ok(html.includes("foo.txt"), "index entry rendered");
});
