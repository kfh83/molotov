// The netwerk stream interfaces are declared as in Firefox 52; later
// declarations live on the nsI*153 twins, which the same objects implement.

"use strict";

const IIDS_52 = {
  nsIBufferedInputStream: "{616f5b48-da09-11d3-8cda-0060b0fc14a3}",
  nsIBufferedOutputStream: "{6476378a-da09-11d3-8cda-0060b0fc14a3}",
  nsIFileInputStream: "{e3d56a20-c7ec-11d3-8cda-0060b0fc14a3}",
  nsIMIMEInputStream: "{dcbce63c-1dd1-11b2-b94d-91f6d49a3161}",
  nsIArrayBufferInputStream: "{3014dde6-aa1c-41db-87d0-48764a3710f6}",
  nsIInputStreamPump: "{400f5468-97e7-4d2b-9c65-a82aecc7ae82}",
  nsIInputChannelThrottleQueue: "{6b4b96fe-3c67-4587-af7b-58b6b17da411}",
};

function stringStream(data) {
  const s = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream
  );
  s.setData(data, -1);
  return s;
}

function readAll(stream) {
  const sis = Cc["@mozilla.org/scriptableinputstream;1"].createInstance(
    Ci.nsIScriptableInputStream
  );
  sis.init(stream);
  let result = "";
  let avail;
  while ((avail = stream.available()) > 0) {
    result += sis.read(avail);
  }
  return result;
}

function readCount(stream, count) {
  const sis = Cc["@mozilla.org/scriptableinputstream;1"].createInstance(
    Ci.nsIScriptableInputStream
  );
  sis.init(stream);
  return sis.read(count);
}

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
});

add_task(function test_buffered_streams() {
  const bis = Cc["@mozilla.org/network/buffered-input-stream;1"].createInstance(
    Ci.nsIBufferedInputStream
  );
  bis.init(stringStream("buffered"), 4096);
  Assert.equal(readAll(bis), "buffered");
  const bis153 = bis.QueryInterface(Ci.nsIBufferedInputStream153);
  Assert.ok(bis153.data instanceof Ci.nsIInputStream);

  const storage = Cc["@mozilla.org/storagestream;1"].createInstance(
    Ci.nsIStorageStream
  );
  storage.init(1024, 0xffffffff);
  const bos = Cc[
    "@mozilla.org/network/buffered-output-stream;1"
  ].createInstance(Ci.nsIBufferedOutputStream);
  Assert.ok(!("data" in bos));
  bos.init(storage.getOutputStream(0), 1024);
  bos.write("out", 3);
  const bos153 = bos.QueryInterface(Ci.nsIBufferedOutputStream153);
  Assert.ok(bos153.data instanceof Ci.nsIOutputStream);
  bos.close();
  Assert.equal(readAll(storage.newInputStream(0)), "out");
});

add_task(function test_file_input_stream() {
  Assert.equal(Ci.nsIFileInputStream.DELETE_ON_CLOSE, 2);
  Assert.equal(Ci.nsIFileInputStream.NO_MAGIC_FILES, undefined);
  Assert.equal(Ci.nsIFileInputStream.CLOSE_ON_EOF, 4);
  Assert.equal(Ci.nsIFileInputStream153.NO_MAGIC_FILES, 64);
  Assert.equal(Ci.nsIFileInputStream153.DELETE_ON_CLOSE, undefined);

  const file = do_get_tempdir();
  file.append("test_nsIInputStreamPump_52.txt");
  file.createUnique(Ci.nsIFile.NORMAL_FILE_TYPE, 0o644);
  const fos = Cc["@mozilla.org/network/file-output-stream;1"].createInstance(
    Ci.nsIFileOutputStream
  );
  fos.init(file, -1, -1, 0);
  fos.write("temporary", 9);
  fos.close();

  const fis = Cc["@mozilla.org/network/file-input-stream;1"].createInstance(
    Ci.nsIFileInputStream
  );
  fis.init(file, -1, -1, Ci.nsIFileInputStream.DELETE_ON_CLOSE);
  Assert.equal(readAll(fis), "temporary");
  Assert.ok(fis.QueryInterface(Ci.nsIFileInputStream153));
  fis.close();
  Assert.ok(!file.exists(), "DELETE_ON_CLOSE removed the file");
});

add_task(function test_mime_stream() {
  const mime = Cc["@mozilla.org/network/mime-input-stream;1"].createInstance(
    Ci.nsIMIMEInputStream
  );
  Assert.equal(mime.addContentLength, false);
  mime.addContentLength = true;
  Assert.equal(mime.addContentLength, true);
  mime.addHeader("X-Test", "52");
  mime.setData(stringStream("body"));
  Assert.ok(mime.data);

  const mime153 = mime.QueryInterface(Ci.nsIMIMEInputStream153);
  const headers = {};
  mime153.visitHeaders((name, value) => {
    headers[name] = value;
  });
  Assert.deepEqual(headers, { "X-Test": "52" });
  Assert.equal(readAll(mime), "body");
  Assert.throws(() => {
    mime.addContentLength = false;
  }, /NS_ERROR_FAILURE/);
});

add_task(function test_array_buffer_stream() {
  const buffer = new TextEncoder().encode("abcdef").buffer;
  const s = Cc["@mozilla.org/io/arraybuffer-input-stream;1"].createInstance(
    Ci.nsIArrayBufferInputStream
  );
  Assert.ok(!("setData153" in s));
  s.setData(buffer, 1, 3);
  Assert.equal(readAll(s), "bcd");

  const s153 = Cc["@mozilla.org/io/arraybuffer-input-stream;1"]
    .createInstance(Ci.nsIArrayBufferInputStream)
    .QueryInterface(Ci.nsIArrayBufferInputStream153);
  s153.setData153(buffer, 4, 10);
  Assert.equal(readAll(s153), "ef");
});

add_task(function test_throttle_queue() {
  const tq = Cc["@mozilla.org/network/throttlequeue;1"].createInstance(
    Ci.nsIInputChannelThrottleQueue
  );
  tq.init(1000, 2000);
  Assert.equal(tq.bytesProcessed(), 0);
  const tq153 = tq.QueryInterface(Ci.nsIInputChannelThrottleQueue153);
  Assert.equal(tq153.bytesProcessed(), 0);
});

add_task(async function test_pump_52() {
  const pump = Cc["@mozilla.org/network/input-stream-pump;1"].createInstance(
    Ci.nsIInputStreamPump
  );
  Assert.ok(!("init153" in pump));
  Assert.ok(!("asyncRead153" in pump));
  Assert.ok(!("reset" in pump));

  // Start at offset 2 and read 5 bytes.
  pump.init(stringStream("0123456789"), 2, 5, 0, 0, true);
  const context = { name: "context" };
  const result = await new Promise((resolve, reject) => {
    let data = "";
    const offsets = [];
    pump.asyncRead(
      {
        onStartRequest(request, ctx) {
          Assert.equal(ctx.wrappedJSObject ?? ctx, context);
        },
        onDataAvailable(request, ctx, stream, offset, count) {
          offsets.push(offset);
          data += readCount(stream, count);
        },
        onStopRequest(request, ctx, status) {
          if (!Components.isSuccessCode(status)) {
            reject(new Components.Exception("pump failed", status));
            return;
          }
          resolve({ data, offsets });
        },
      },
      context
    );
  });
  Assert.equal(result.data, "23456");
  Assert.equal(result.offsets[0], 0);
});

add_task(async function test_pump_153() {
  const pump = Cc["@mozilla.org/network/input-stream-pump;1"]
    .createInstance(Ci.nsIInputStreamPump)
    .QueryInterface(Ci.nsIInputStreamPump153);
  Assert.equal(typeof pump.reset, "function");
  pump.init153(stringStream("pumped"), 0, 0, true);
  const data = await new Promise((resolve, reject) => {
    let read = "";
    pump.asyncRead153({
      onStartRequest153() {},
      onDataAvailable153(request, stream, offset, count) {
        read += readCount(stream, count);
      },
      onStopRequest153(request, status) {
        if (!Components.isSuccessCode(status)) {
          reject(new Components.Exception("pump failed", status));
          return;
        }
        resolve(read);
      },
    });
  });
  Assert.equal(data, "pumped");
});
