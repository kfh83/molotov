// mozIJSSubScriptLoader is declared as in Firefox 52 (loadSubScript takes a
// charset, precompileScript exists); the later declaration lives on
// mozIJSSubScriptLoader153, which the same object implements.

const LATIN1_E_ACUTE = [0x76, 0x61, 0x72, 0x20, 0x73, 0x20, 0x3d, 0x20, 0x27,
  0xe9, 0x27, 0x3b, 0x20, 0x73, 0x3b]; // var s = 'é'; s;  (é as 0xE9)
const UTF8_E_ACUTE = [0x76, 0x61, 0x72, 0x20, 0x73, 0x20, 0x3d, 0x20, 0x27,
  0xc3, 0xa9, 0x27, 0x3b, 0x20, 0x73, 0x3b]; // var s = 'é'; s;  (é as UTF-8)

async function writeScript(name, bytes) {
  const file = do_get_tempdir();
  file.append(name);
  await IOUtils.write(file.path, new Uint8Array(bytes));
  return Services.io.newFileURI(file).spec;
}

add_task(function test_iids() {
  Assert.equal(
    Ci.mozIJSSubScriptLoader.number,
    "{19533e7b-f321-4ef1-bc59-6e812dc2a733}"
  );
  Assert.notEqual(
    Ci.mozIJSSubScriptLoader153.number,
    Ci.mozIJSSubScriptLoader.number
  );
  const loader = Cc["@mozilla.org/moz/jssubscript-loader;1"].getService(
    Ci.mozIJSSubScriptLoader
  );
  Assert.ok("precompileScript" in loader);
  Assert.ok("loadSubScriptWithOptions" in loader);
  Assert.ok(loader instanceof Ci.mozIJSSubScriptLoader153);
});

add_task(async function test_charset() {
  const latin1 = await writeScript("subscript_52_latin1.js", LATIN1_E_ACUTE);
  const utf8 = await writeScript("subscript_52_utf8.js", UTF8_E_ACUTE);
  const loader = Services.scriptloader;

  // The 52 signature: a charset as third argument, the completion value as
  // result, and local file: URLs allowed.
  Assert.equal(loader.loadSubScript(latin1, {}, "ISO-8859-1"), "\u00e9");
  Assert.equal(loader.loadSubScript(utf8, {}, "UTF-8"), "\u00e9");
  // Without a charset, 52 read the script as Latin-1; valid UTF-8 is read as
  // UTF-8.
  Assert.equal(loader.loadSubScript(latin1, {}), "\u00e9");
  Assert.equal(loader.loadSubScript(utf8), "\u00e9");

  Assert.equal(
    loader.loadSubScriptWithOptions(latin1, {
      target: {},
      charset: "windows-1252",
    }),
    "\u00e9"
  );
  Assert.equal(
    loader.loadSubScriptWithOptions(utf8, {
      target: {},
      wantReturnValue: false,
    }),
    undefined
  );

  // Script reaches the 52 loadSubScript through either twin.
  const loader153 = loader.QueryInterface(Ci.mozIJSSubScriptLoader153);
  Assert.equal(loader153.loadSubScript(utf8, {}), "\u00e9");
});

add_task(async function test_precompileScript() {
  const url = await writeScript("subscript_52_precompile.js", UTF8_E_ACUTE);
  const uri = Services.io.newURI(url);
  const subject = await new Promise(resolve => {
    Services.scriptloader.precompileScript(
      uri,
      Services.scriptSecurityManager.getSystemPrincipal(),
      {
        observe(aSubject, aTopic) {
          Assert.equal(aTopic, "script-precompiled");
          resolve(aSubject);
        },
      }
    );
  });
  Assert.equal(subject.QueryInterface(Ci.nsIURI).spec, url);
});
