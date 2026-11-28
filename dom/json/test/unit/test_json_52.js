/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

function newJSON() {
  return Cc["@mozilla.org/dom/json;1"].createInstance(Ci.nsIJSON);
}

add_task(function test_interface() {
  Assert.equal(Ci.nsIJSON.number, "{083aebb0-7790-43b2-ae81-9e404e626236}");
  let json = newJSON();
  Assert.ok(json instanceof Ci.nsIJSON);
  Assert.equal(typeof json.encode, "function");
  Assert.equal(typeof json.decode, "function");
  Assert.equal(typeof json.encodeToStream, "function");
  Assert.equal(typeof json.decodeFromStream, "function");
});

add_task(function test_string_round_trip() {
  let json = newJSON();
  let obj = { a: 1, s: "caf\u00e9 \u20ac \ud83d\ude00", list: [1, null, true], nested: { x: "y" } };
  let text = json.encode(obj);
  Assert.equal(text, JSON.stringify(obj));
  Assert.deepEqual(json.decode(text), obj);
  Assert.equal(json.encode(), null);
  Assert.equal(json.encode(5), null);
  Assert.deepEqual(json.decode("[1,2,3]"), [1, 2, 3]);
  Assert.throws(() => json.decode("{bad"), /SyntaxError|NS_ERROR_FAILURE/);
});

function encodeToBytes(json, obj, charset, writeBOM) {
  let storage = Cc["@mozilla.org/storagestream;1"].createInstance(Ci.nsIStorageStream);
  storage.init(1024, 0xffffffff);
  let out = storage.getOutputStream(0);
  json.encodeToStream(out, charset, writeBOM, obj);
  out.close();
  return storage;
}

function decodeStorage(json, storage) {
  let input = storage.newInputStream(0);
  try {
    return json.decodeFromStream(input, input.available());
  } finally {
    input.close();
  }
}

function readBytes(storage) {
  let input = storage.newInputStream(0);
  let bin = Cc["@mozilla.org/binaryinputstream;1"].createInstance(Ci.nsIBinaryInputStream);
  bin.setInputStream(input);
  let bytes = bin.readByteArray(input.available());
  input.close();
  return bytes;
}

add_task(function test_stream_round_trip() {
  let json = newJSON();
  let obj = { key: "value \u00e9\u4e2d\ud83d\ude00", n: [1, 2, { deep: false }] };
  let expected = JSON.stringify(obj);
  let boms = {
    "UTF-8": [0xef, 0xbb, 0xbf],
    "UTF-16LE": [0xff, 0xfe],
    "UTF-16BE": [0xfe, 0xff],
  };
  for (let charset of ["UTF-8", "UTF-16LE", "UTF-16BE"]) {
    for (let writeBOM of [false, true]) {
      let storage = encodeToBytes(json, obj, charset, writeBOM);
      let bytes = readBytes(storage);
      let bom = boms[charset];
      if (writeBOM) {
        Assert.equal(bytes.slice(0, bom.length).join(), bom.join(), `${charset} BOM`);
      } else {
        Assert.equal(bytes[0], charset == "UTF-16BE" ? 0 : "{".charCodeAt(0));
      }
      let decoded = decodeStorage(json, storage);
      Assert.equal(JSON.stringify(decoded), expected, `${charset} BOM=${writeBOM}`);
    }
  }

  let ascii = { a: "b" };
  let utf8 = readBytes(encodeToBytes(json, ascii, "UTF-8", false));
  let utf16le = readBytes(encodeToBytes(json, ascii, "UTF-16LE", false));
  let utf16be = readBytes(encodeToBytes(json, ascii, "UTF-16BE", false));
  Assert.equal(utf16le.length, utf8.length * 2);
  Assert.equal(utf16be.length, utf16le.length);
  Assert.equal(utf16le[0], "{".charCodeAt(0));
  Assert.equal(utf16le[1], 0);
  Assert.equal(utf16be[0], 0);
  Assert.equal(utf16be[1], "{".charCodeAt(0));

  Assert.throws(
    () => encodeToBytes(json, ascii, "ISO-8859-1", false),
    /NS_ERROR_INVALID_ARG/
  );
});

add_task(function test_decode_short_stream() {
  let json = newJSON();
  let input = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream
  );
  input.setByteStringData("[]");
  Assert.deepEqual(json.decodeFromStream(input, 2), []);
});
