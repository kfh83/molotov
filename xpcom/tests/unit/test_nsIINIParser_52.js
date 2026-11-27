// nsIINIParser, nsIINIParserWriter and nsIINIParserFactory are declared as in
// Firefox 52; later additions live on the 153-suffixed interfaces, which the
// same objects implement.

const CONTRACT = "@mozilla.org/xpcom/ini-parser-factory;1";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIINIParser.number,
    "{7eb955f6-3e78-4d39-b72f-c1bf12a94bce}"
  );
  Assert.equal(
    Ci.nsIINIParserWriter.number,
    "{b67bb24b-31a3-4a6a-a5d9-0485c9af5a04}"
  );
  Assert.equal(
    Ci.nsIINIParserFactory.number,
    "{ccae7ea5-1218-4b51-aecb-c2d8ecd46af9}"
  );
  Assert.notEqual(Ci.nsIINIParser153.number, Ci.nsIINIParser.number);
  Assert.notEqual(
    Ci.nsIINIParserWriter153.number,
    Ci.nsIINIParserWriter.number
  );
  Assert.notEqual(
    Ci.nsIINIParserFactory153.number,
    Ci.nsIINIParserFactory.number
  );
  Assert.equal(Ci.nsIINIParserWriter.WRITE_UTF16, 1);
  Assert.ok(!("WRITE_UTF16" in Ci.nsIINIParserWriter153));
});

add_task(async function test_52_shape() {
  const file = do_get_profile();
  file.append("test_nsIINIParser_52.ini");
  do_get_file("data/iniparser09.ini").copyTo(file.parent, file.leafName);

  const factory = Cc[CONTRACT].getService(Ci.nsIINIParserFactory);
  Assert.ok(!("createINIParser153" in factory));
  Assert.throws(
    () => factory.createINIParser(),
    e => e.result == Cr.NS_ERROR_XPC_NOT_ENOUGH_ARGS,
    "the 52 factory requires a file"
  );

  const parser = factory.createINIParser(file);
  Assert.ok(!("initFromString" in parser));
  Assert.equal(parser.getString("section1", "name1"), "value1");

  const writer = parser.QueryInterface(Ci.nsIINIParserWriter);
  Assert.ok(!("deleteString" in writer));
  Assert.ok(!("writeToString" in writer));
  Assert.ok(!("writeFile153" in writer));

  // Without a file, writeFile writes back to the file the parser read.
  writer.setString("section1", "name1", "value2");
  writer.writeFile();
  Assert.equal(
    factory.createINIParser(file).getString("section1", "name1"),
    "value2"
  );

  writer.writeFile(null, Ci.nsIINIParserWriter.WRITE_UTF16);
  const bytes = await IOUtils.read(file.path);
  if (mozinfo.os == "win") {
    Assert.deepEqual([bytes[0], bytes[1]], [0xff, 0xfe], "UTF-16LE BOM");
  } else {
    Assert.equal(bytes[0], "[".charCodeAt(0), "UTF-8 outside Windows");
  }
  Assert.equal(
    factory.createINIParser(file).getString("section1", "name1"),
    "value2"
  );

  Assert.ok(parser instanceof Ci.nsIINIParser153);
  Assert.ok(parser instanceof Ci.nsIINIParserWriter153);

  // Once the shared wrapper also carries the 153 interface, the 52 name keeps
  // its 52 signature and the 153 signature is reachable as createINIParser153.
  const factory153 = factory.QueryInterface(Ci.nsIINIParserFactory153);
  Assert.throws(
    () => factory153.createINIParser(),
    e => e.result == Cr.NS_ERROR_XPC_NOT_ENOUGH_ARGS
  );
  Assert.ok("initFromString" in factory153.createINIParser153());
});

add_task(function test_153_shape() {
  const factory = Cc[CONTRACT].getService(Ci.nsIINIParserFactory153);
  const parser = factory.createINIParser153();
  parser.initFromString("[s]\na=1\nb=2\n");
  Assert.equal(parser.getString("s", "b"), "2");

  const writer = parser.QueryInterface(Ci.nsIINIParserWriter153);
  writer.deleteString("s", "b");
  const text = writer.writeToString();
  Assert.ok(text.includes("a=1"));
  Assert.ok(!text.includes("b=2"));

  const file = do_get_profile();
  file.append("test_nsIINIParser_153.ini");
  writer.writeFile153(file);
  const containedErrors = {};
  const reread = factory.createINIParser153(file, containedErrors);
  Assert.strictEqual(containedErrors.value, false);
  Assert.equal(reread.getString("s", "a"), "1");

  Assert.ok(factory instanceof Ci.nsIINIParserFactory);
  Assert.ok(parser instanceof Ci.nsIINIParser);
  Assert.ok(parser instanceof Ci.nsIINIParserWriter);
});
