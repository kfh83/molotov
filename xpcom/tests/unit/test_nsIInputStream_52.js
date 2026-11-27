// The stream interfaces are declared as in Firefox 52; later declarations
// live on the nsI*153 twins, which the same objects implement.

const IIDS_52 = {
  nsIInputStream: "{53cdbc97-c2d7-4e30-b2c3-45b2ee79db18}",
  nsIOutputStream: "{0d0acd2a-61b4-11d4-9877-00c04fa0cf4a}",
  nsISeekableStream: "{8429d350-1040-4661-8b71-f2a6ba455980}",
  nsIBinaryInputStream: "{899b826b-2eb3-469c-8b31-4c29f5d341a6}",
  nsIBinaryOutputStream: "{204ee610-8765-11d3-90cf-0040056a906e}",
  nsIConverterInputStream: "{fc66ffb6-5404-4908-a4a3-27f92fa0579d}",
  nsIConverterOutputStream: "{4b71113a-cb0d-479f-8ed5-01daeba2e8d4}",
  nsIMultiplexInputStream: "{a076fd12-1dd1-11b2-b19a-d53b5dffaade}",
  nsIStringInputStream: "{450cd2d4-f0fd-424d-b365-b1251f80fd53}",
};

function newStorage() {
  const storage = Cc["@mozilla.org/storagestream;1"].createInstance(
    Ci.nsIStorageStream
  );
  storage.init(1024, 0xffffffff);
  return storage;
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

function stringStream(data) {
  const s = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream
  );
  s.setData(data, -1);
  return s;
}

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
});

add_task(function test_input_output_streams() {
  const storage = newStorage();
  const out = storage.getOutputStream(0);
  Assert.ok(!("streamStatus" in out));
  out.write("hello", 5);
  const out153 = out.QueryInterface(Ci.nsIOutputStream153);
  out153.streamStatus();
  out.close();

  const input = storage.newInputStream(0);
  Assert.ok(!("streamStatus" in input));
  Assert.equal(input.available(), 5);
  const input153 = input.QueryInterface(Ci.nsIInputStream153);
  input153.streamStatus();

  const seekable = input.QueryInterface(Ci.nsISeekableStream);
  seekable.seek(Ci.nsISeekableStream.NS_SEEK_SET, 2);
  Assert.equal(seekable.tell(), 2);
  Assert.ok(input.QueryInterface(Ci.nsISeekableStream153));
  Assert.equal(readAll(input), "llo");

  input.close();
  Assert.throws(() => input153.streamStatus(), /NS_BASE_STREAM_CLOSED/);
});

add_task(function test_binary_streams() {
  const storage = newStorage();
  const bos = Cc["@mozilla.org/binaryoutputstream;1"].createInstance(
    Ci.nsIBinaryOutputStream
  );
  bos.setOutputStream(storage.getOutputStream(0));
  Assert.ok(!("writeByteArray153" in bos));
  Assert.ok(!("writeBytes153" in bos));
  bos.writeByteArray([1, 2, 3], 3);
  bos.writeBytes("ab", 2);
  const bos153 = bos.QueryInterface(Ci.nsIBinaryOutputStream153);
  bos153.writeByteArray153([4, 5]);
  bos.close();

  const bis = Cc["@mozilla.org/binaryinputstream;1"].createInstance(
    Ci.nsIBinaryInputStream
  );
  bis.setInputStream(storage.newInputStream(0));
  Assert.ok(!("readByteArray153" in bis));
  Assert.ok(!("streamStatus" in bis));
  Assert.deepEqual(bis.readByteArray(3), [1, 2, 3]);
  Assert.equal(bis.readBytes(2), "ab");
  const buffer = new ArrayBuffer(1);
  Assert.equal(bis.readArrayBuffer(1, buffer), 1);
  Assert.deepEqual([...new Uint8Array(buffer)], [4]);
  const bis153 = bis.QueryInterface(Ci.nsIBinaryInputStream153);
  Assert.deepEqual(bis153.readByteArray153(1), [5]);
});

add_task(function test_string_stream() {
  const s = stringStream("hello");
  Assert.equal(s.available(), 5);
  s.setData("abc", 2);
  Assert.equal(readAll(s), "ab");

  const s153 = s.QueryInterface(Ci.nsIStringInputStream153);
  s153.setByteStringData("xyz");
  Assert.equal(s.available(), 3);
});

add_task(function test_multiplex_stream() {
  const m = Cc["@mozilla.org/io/multiplex-input-stream;1"].createInstance(
    Ci.nsIMultiplexInputStream
  );
  m.appendStream(stringStream("A"));
  m.appendStream(stringStream("C"));
  m.insertStream(stringStream("B"), 1);
  Assert.equal(m.count, 3);
  m.removeStream(0);
  Assert.equal(m.count, 2);
  Assert.equal(m.available(), 2);
  Assert.equal(readAll(m), "BC");
  Assert.ok(m.QueryInterface(Ci.nsIMultiplexInputStream153));
  Assert.ok(m.QueryInterface(Ci.nsIInputStream153));
});

add_task(function test_converter_streams() {
  Assert.equal(Ci.nsIConverterInputStream.ERRORS_ARE_FATAL, undefined);
  Assert.equal(Ci.nsIConverterInputStream153.ERRORS_ARE_FATAL, 0);

  let storage = newStorage();
  const cos = Cc["@mozilla.org/intl/converter-output-stream;1"].createInstance(
    Ci.nsIConverterOutputStream
  );
  Assert.ok(!("init153" in cos));
  cos.init(storage.getOutputStream(0), "windows-1252", 0, 0x3f);
  Assert.ok(cos.writeString("a\u4e00b"));
  cos.close();
  Assert.equal(readAll(storage.newInputStream(0)), "a?b");

  storage = newStorage();
  const strict = Cc[
    "@mozilla.org/intl/converter-output-stream;1"
  ].createInstance(Ci.nsIConverterOutputStream);
  strict.init(storage.getOutputStream(0), "windows-1252", 0, 0);
  Assert.throws(
    () => strict.writeString("\u4e00"),
    /NS_ERROR_LOSS_OF_SIGNIFICANT_DATA/
  );

  storage = newStorage();
  const cos153 = Cc["@mozilla.org/intl/converter-output-stream;1"]
    .createInstance(Ci.nsIConverterOutputStream)
    .QueryInterface(Ci.nsIConverterOutputStream153);
  cos153.init153(storage.getOutputStream(0), "UTF-8");
  Assert.ok(cos153.writeString("\u00e9"));
  cos153.close();
  Assert.equal(storage.newInputStream(0).available(), 2);

  const cis = Cc["@mozilla.org/intl/converter-input-stream;1"].createInstance(
    Ci.nsIConverterInputStream
  );
  Assert.ok(cis.QueryInterface(Ci.nsIConverterInputStream153));
});
