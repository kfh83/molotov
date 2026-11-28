"use strict";

function gzipCompressString(string, obs) {
  const scs = Cc["@mozilla.org/streamConverters;1"].getService(
    Ci.nsIStreamConverterService153
  );
  const listener = Cc["@mozilla.org/network/stream-loader;1"].createInstance(
    Ci.nsIStreamLoader
  );
  listener.init(obs);
  const converter = scs.asyncConvertData153(
    "uncompressed",
    "gzip",
    listener,
    null
  );
  const stringStream = Cc[
    "@mozilla.org/io/string-input-stream;1"
  ].createInstance(Ci.nsIStringInputStream153);
  stringStream.setByteStringData(string);
  converter.onStartRequest153(null);
  converter.onDataAvailable153(null, stringStream, 0, string.length);
  converter.onStopRequest153(null, Cr.NS_OK);
}

const ORIGINAL_JS_CONTENT = `console.log("original javascript content");`;

function handleRequest(request, response) {
  response.processAsync();

  // Generate data
  response.setHeader("Content-Type", "application/javascript", false);
  response.setHeader("Content-Encoding", "gzip", false);

  const observer = {
    onStreamComplete(loader, context, status, length, result) {
      const buffer = String.fromCharCode.apply(this, result);
      response.setHeader("Content-Length", "" + buffer.length, false);
      response.write(buffer);
      response.finish();
    },
  };
  gzipCompressString(ORIGINAL_JS_CONTENT, observer);
}
