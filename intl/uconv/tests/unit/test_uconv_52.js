// nsIScriptableUnicodeConverter and nsITextToSubURI are declared as in
// Firefox 52. The later declarations live on as
// nsIScriptableUnicodeConverter153 (charset153) and nsITextToSubURI153
// (ConvertAndEscape153, UnEscapeAndConvert153, unEscapeURIForUI153),
// implemented by the same objects.

"use strict";

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIScriptableUnicodeConverter.number,
    "{f36ee324-5c1c-437f-ba10-2b4db7a18031}"
  );
  Assert.equal(
    Ci.nsITextToSubURI.number,
    "{8b042e24-6f87-11d3-b3c8-00805f8a6670}"
  );
  Assert.notEqual(
    Ci.nsIScriptableUnicodeConverter153.number,
    Ci.nsIScriptableUnicodeConverter.number
  );
  Assert.notEqual(Ci.nsITextToSubURI153.number, Ci.nsITextToSubURI.number);
});

add_task(function test_converter() {
  let conv = Cc[
    "@mozilla.org/intl/scriptableunicodeconverter"
  ].createInstance(Ci.nsIScriptableUnicodeConverter);
  Assert.ok(conv instanceof Ci.nsIScriptableUnicodeConverter153);

  // 52 reports the label as set; 153 the encoding name.
  conv.charset = "utf-8";
  Assert.equal(conv.charset, "utf-8");
  Assert.equal(conv.charset153, "UTF-8");

  Assert.deepEqual(conv.convertToByteArray("\u00e9a"), [0xc3, 0xa9, 0x61]);
  Assert.equal(conv.convertFromByteArray([0xc3, 0xa9, 0x61], 3), "\u00e9a");
  let stream = conv.convertToInputStream("\u00e9a");
  Assert.equal(
    NetUtil.readInputStreamToString(stream, stream.available()),
    "\u00c3\u00a9a"
  );
  Assert.equal(conv.ConvertToUnicode("\u00c3\u00a9"), "\u00e9");

  conv.charset153 = "windows-1252";
  Assert.equal(conv.charset153, "windows-1252");
  Assert.equal(conv.charset, "windows-1252");
  Assert.equal(conv.ConvertFromUnicode("\u00e9") + conv.Finish(), "\u00e9");

  // NS_ERROR_UCONV_NOCONV has no xpc.msg entry (neither in 52), so the
  // exception carries only the code.
  const NS_ERROR_UCONV_NOCONV = 0x80500001;
  Assert.throws(
    () => {
      conv.charset = "no-such-charset";
    },
    e => e.result == NS_ERROR_UCONV_NOCONV
  );
});

add_task(function test_texttosuburi() {
  let textToSubURI = Cc["@mozilla.org/intl/texttosuburi;1"].getService(
    Ci.nsITextToSubURI
  );
  Assert.ok(textToSubURI instanceof Ci.nsITextToSubURI153);

  Assert.equal(textToSubURI.ConvertAndEscape("utf-8", "\u00e9 a"), "%C3%A9+a");
  Assert.equal(textToSubURI.UnEscapeAndConvert("utf-8", "%C3%A9"), "\u00e9");
  Assert.equal(textToSubURI.ConvertAndEscape153("utf-8", "\u00e9"), "%C3%A9");
  Assert.equal(
    textToSubURI.UnEscapeAndConvert153("windows-1252", "%E9"),
    "\u00e9"
  );

  // 52's form takes the charset first and decodes with it.
  Assert.equal(
    textToSubURI.unEscapeURIForUI("windows-1252", "http://x/%E9"),
    "http://x/\u00e9"
  );
  Assert.throws(
    () => textToSubURI.unEscapeURIForUI("http://x/%C3%A9"),
    /Not enough arguments/
  );
  Assert.equal(
    textToSubURI.unEscapeURIForUI153("http://x/%E9"),
    "http://x/%E9"
  );
  Assert.equal(
    Services.textToSubURI.unEscapeURIForUI153("http://x/%C3%A9"),
    "http://x/\u00e9"
  );
  Assert.equal(
    textToSubURI.unEscapeNonAsciiURI("UTF-8", "http://x/%C3%A9%20"),
    "http://x/\u00e9%20"
  );
});
