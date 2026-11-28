/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The libjar interfaces as 52 declared them, beside their 153 twins.

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

function readAll(stream) {
  return NetUtil.readInputStreamToString(stream, stream.available());
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIZipReader.number,
    "{9ba4ef54-e0a0-4f65-9d23-128482448885}"
  );
  Assert.equal(
    Ci.nsIZipReaderCache.number,
    "{31179807-9fcd-46c4-befa-2ade209a394b}"
  );
  Assert.equal(
    Ci.nsIJARChannel.number,
    "{e72b179b-d5df-4d87-b5de-fd73a65c60f6}"
  );
  Assert.equal(Ci.nsIJARURI.number, "{646a508c-f786-4e14-be6d-8dda2a633c60}");
  for (let name of [
    "nsIZipReader153",
    "nsIZipReaderCache153",
    "nsIJARChannel153",
    "nsIJARURI153",
  ]) {
    Assert.ok(name in Ci, name);
    Assert.notEqual(Ci[name].number, Ci[name.slice(0, -3)].number);
  }
});

add_task(function test_zip_reader() {
  let file = do_get_file("data/test_bug333423.zip");
  let reader = Cc["@mozilla.org/libjar/zip-reader;1"].createInstance(
    Ci.nsIZipReader
  );
  reader.open(file);

  Assert.equal(typeof reader.getInputStreamWithSpec, "function");
  Assert.equal(typeof reader.getSigningCert, "function");
  Assert.ok("manifestEntriesCount" in reader);

  let spec = "jar:" + Services.io.newFileURI(file).spec + "!/";
  let listing = readAll(reader.getInputStreamWithSpec(spec, ""));
  Assert.ok(
    listing.startsWith(
      "300: " + spec + "\n200: filename content-length last-modified"
    ),
    listing
  );
  // getInputStream keeps the listing without the 300 line.
  Assert.ok(readAll(reader.getInputStream("")).startsWith("200: "));

  // An unsigned archive has no signer and no manifest entries.
  Assert.equal(reader.getSigningCert(""), null);
  Assert.equal(reader.manifestEntriesCount, 0);

  Assert.ok(reader instanceof Ci.nsIZipReader153);
  let entries = reader.QueryInterface(Ci.nsIZipReader153).findEntries("*");
  Assert.ok(entries.hasMore());
  reader.close();
});

add_task(function test_zip_reader_cache() {
  let cache = Cc["@mozilla.org/libjar/zip-reader-cache;1"].createInstance(
    Ci.nsIZipReaderCache
  );
  Assert.ok(!("getZipIfCached" in cache));
  cache.init(4);
  let file = do_get_file("data/test_bug333423.zip");
  Assert.equal(cache.isCached(file), false);
  let zip = cache.getZip(file);
  Assert.ok(zip instanceof Ci.nsIZipReader);
  Assert.equal(cache.isCached(file), true);

  cache.QueryInterface(Ci.nsIZipReaderCache153);
  Assert.equal(typeof cache.getZipIfCached, "function");
  Assert.ok(cache.getZipIfCached(file) instanceof Ci.nsIZipReader);
});

add_task(function test_jar_uri_and_channel() {
  let file = do_get_file("data/test_bug333423.zip");
  let fileURI = Services.io.newFileURI(file);
  let uri = Services.io.newURI("jar:" + fileURI.spec + "!/a.txt");
  Assert.ok(uri instanceof Ci.nsIJARURI);
  Assert.ok(uri instanceof Ci.nsIJARURI153);
  Assert.equal(uri.JAREntry, "a.txt");

  // 52's JAREntry is writable on a URI script created.
  uri.JAREntry = "b/c.txt";
  Assert.equal(uri.JAREntry, "b/c.txt");
  Assert.equal(uri.spec, "jar:" + fileURI.spec + "!/b/c.txt");

  let other = Services.io.newURI("file:///other.zip");
  let clone = uri.cloneWithJARFile(other);
  Assert.ok(clone instanceof Ci.nsIJARURI);
  Assert.ok(clone.JARFile.equals(other));
  Assert.equal(clone.JAREntry, "b/c.txt");

  let chan = NetUtil.newChannel({
    uri: "jar:" + fileURI.spec + "!/",
    loadUsingSystemPrincipal: true,
  });
  Assert.ok(chan instanceof Ci.nsIJARChannel);
  Assert.ok(!("ensureCached" in chan));
  Assert.equal(chan.isUnsafe, false);
  Assert.ok("jarFile" in chan);

  chan.QueryInterface(Ci.nsIJARChannel153);
  Assert.equal(typeof chan.ensureCached(), "boolean");
});
