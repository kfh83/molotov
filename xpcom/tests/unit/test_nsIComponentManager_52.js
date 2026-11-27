// nsIComponentManager, nsIComponentRegistrar and nsISupportsPrimitive are
// declared as in Firefox 52. The later component manager and registrar live
// on as nsIComponentManager153 and nsIComponentRegistrar153, implemented by
// the same object. Bootstrapped manifest locations register chrome at runtime
// from a directory or an XPI, as in 52.

const SUPPORTS_ID_CID = "{acf8dc40-4a25-11d3-9890-006008962422}";
const SUPPORTS_ID_CONTRACT = "@mozilla.org/supports-id;1";
const BOOTSTRAP_CONTRACT = "@mozilla.org/test/molotov-bootstrap52;1";

function enumerate(enumerator, iface) {
  const result = [];
  while (enumerator.hasMoreElements()) {
    result.push(enumerator.getNext().QueryInterface(iface));
  }
  return result;
}

async function makeAddon(name) {
  const dir = Services.dirsvc.get("TmpD", Ci.nsIFile);
  dir.append(name);
  dir.createUnique(Ci.nsIFile.DIRECTORY_TYPE, 0o755);
  await IOUtils.writeUTF8(
    PathUtils.join(dir.path, "chrome.manifest"),
    `content ${name} content/\n` +
      `contract ${BOOTSTRAP_CONTRACT} ${SUPPORTS_ID_CID}\n`
  );
  await IOUtils.makeDirectory(PathUtils.join(dir.path, "content"));
  await IOUtils.writeUTF8(PathUtils.join(dir.path, "content", "a.txt"), "a");
  return dir;
}

function convertChromeURL(spec) {
  const cr = Cc["@mozilla.org/chrome/chrome-registry;1"].getService(
    Ci.nsIChromeRegistry
  );
  return cr.convertChromeURL(Services.io.newURI(spec)).spec;
}

add_task(function test_iids_and_members() {
  Assert.equal(
    Ci.nsIComponentManager.number,
    "{d604ffc3-1ba3-4f6c-b65f-1ed4199364c3}"
  );
  Assert.equal(
    Ci.nsIComponentRegistrar.number,
    "{2417cbfe-65ad-48a6-b4b6-eb84db174392}"
  );
  Assert.equal(
    Ci.nsISupportsPrimitive.number,
    "{d0d4b136-1dd1-11b2-9371-f0727ef827c0}"
  );
  Assert.equal(Ci.nsISupportsPrimitive.TYPE_VOID, 16);
  Assert.notEqual(
    Ci.nsIComponentManager153.number,
    Ci.nsIComponentManager.number
  );
  Assert.notEqual(
    Ci.nsIComponentRegistrar153.number,
    Ci.nsIComponentRegistrar.number
  );

  const cm = Components.manager;
  Assert.ok("addBootstrappedManifestLocation" in cm);
  Assert.ok("removeBootstrappedManifestLocation" in cm);
  Assert.ok(!("getComponentESModules" in cm));

  const registrar = cm.QueryInterface(Ci.nsIComponentRegistrar);
  Assert.ok("enumerateCIDs" in registrar);
  Assert.ok("enumerateContractIDs" in registrar);
  Assert.ok("CIDToContractID" in registrar);
  Assert.ok(!("getContractIDs" in registrar));

  const cm153 = cm.QueryInterface(Ci.nsIComponentManager153);
  Assert.ok(Array.isArray(Array.from(cm153.getComponentESModules())));
});

add_task(function test_enumerate() {
  const registrar = Components.manager.QueryInterface(
    Ci.nsIComponentRegistrar
  );
  const contracts = enumerate(
    registrar.enumerateContractIDs(),
    Ci.nsISupportsCString
  ).map(c => c.data);
  Assert.ok(contracts.includes(SUPPORTS_ID_CONTRACT));
  Assert.ok(contracts.includes("@mozilla.org/observer-service;1"));

  const registrar153 = registrar.QueryInterface(Ci.nsIComponentRegistrar153);
  Assert.deepEqual(contracts.sort(), registrar153.getContractIDs().sort());

  const cids = enumerate(registrar.enumerateCIDs(), Ci.nsISupportsID).map(
    c => c.data.number
  );
  Assert.ok(cids.includes(SUPPORTS_ID_CID));
  Assert.equal(
    registrar.contractIDToCID(SUPPORTS_ID_CONTRACT).number,
    SUPPORTS_ID_CID
  );
});

add_task(function test_supports_id() {
  const sid = Cc[SUPPORTS_ID_CONTRACT].createInstance(Ci.nsISupportsID);
  Assert.ok(sid instanceof Ci.nsISupportsPrimitive);
  Assert.equal(sid.type, Ci.nsISupportsPrimitive.TYPE_ID);
  Assert.equal(sid.data, null);
  Assert.equal(sid.toString(), "null");

  const id = Components.ID(SUPPORTS_ID_CID);
  sid.data = id;
  Assert.ok(sid.data.equals(id));
  Assert.equal(sid.toString(), SUPPORTS_ID_CID);
});

add_task(function test_supports_primitive_153() {
  Assert.notEqual(
    Ci.nsISupportsPrimitive153.number,
    Ci.nsISupportsPrimitive.number
  );
  Assert.ok(!("TYPE_VOID" in Ci.nsISupportsPrimitive153));

  const primitives = {
    "supports-id": ["nsISupportsID", "TYPE_ID"],
    "supports-cstring": ["nsISupportsCString", "TYPE_CSTRING"],
    "supports-string": ["nsISupportsString", "TYPE_STRING"],
    "supports-PRBool": ["nsISupportsPRBool", "TYPE_PRBOOL"],
    "supports-PRUint8": ["nsISupportsPRUint8", "TYPE_PRUINT8"],
    "supports-PRUint16": ["nsISupportsPRUint16", "TYPE_PRUINT16"],
    "supports-PRUint32": ["nsISupportsPRUint32", "TYPE_PRUINT32"],
    "supports-PRUint64": ["nsISupportsPRUint64", "TYPE_PRUINT64"],
    "supports-PRTime": ["nsISupportsPRTime", "TYPE_PRTIME"],
    "supports-char": ["nsISupportsChar", "TYPE_CHAR"],
    "supports-PRInt16": ["nsISupportsPRInt16", "TYPE_PRINT16"],
    "supports-PRInt32": ["nsISupportsPRInt32", "TYPE_PRINT32"],
    "supports-PRInt64": ["nsISupportsPRInt64", "TYPE_PRINT64"],
    "supports-float": ["nsISupportsFloat", "TYPE_FLOAT"],
    "supports-double": ["nsISupportsDouble", "TYPE_DOUBLE"],
    "supports-interface-pointer": [
      "nsISupportsInterfacePointer",
      "TYPE_INTERFACE_POINTER",
    ],
  };
  for (const [name, [iface, type]] of Object.entries(primitives)) {
    const prim = Cc[`@mozilla.org/${name};1`].createInstance(Ci[iface]);
    const prim153 = prim.QueryInterface(Ci.nsISupportsPrimitive153);
    Assert.equal(prim153.type, Ci.nsISupportsPrimitive153[type], name);
    Assert.equal(prim153.type, Ci.nsISupportsPrimitive[type], name);
  }
});

add_task(async function test_bootstrapped_directory() {
  const cm = Components.manager;
  const registrar = cm.QueryInterface(Ci.nsIComponentRegistrar);
  const name = "molotovboot52dir";
  const dir = await makeAddon(name);
  const url = `chrome://${name}/content/a.txt`;
  Assert.throws(() => convertChromeURL(url), /NS_ERROR/);

  cm.addBootstrappedManifestLocation(dir);
  const file = dir.clone();
  file.append("content");
  file.append("a.txt");
  Assert.equal(convertChromeURL(url), Services.io.newFileURI(file).spec);
  // Bootstrapped manifests may only register chrome.
  Assert.ok(!registrar.isContractIDRegistered(BOOTSTRAP_CONTRACT));

  const manifest = dir.clone();
  manifest.append("chrome.manifest");
  const locations = cm.getManifestLocations();
  const specs = [];
  for (let i = 0; i < locations.length; i++) {
    specs.push(locations.queryElementAt(i, Ci.nsIURI).spec);
  }
  Assert.ok(specs.includes(Services.io.newFileURI(manifest).spec));

  cm.removeBootstrappedManifestLocation(dir);
  Assert.throws(() => convertChromeURL(url), /NS_ERROR/);
});

add_task(async function test_bootstrapped_xpi() {
  const cm = Components.manager;
  const name = "molotovboot52xpi";
  const dir = await makeAddon(name);
  const xpi = dir.parent.clone();
  xpi.append(`${dir.leafName}.xpi`);
  const writer = Cc["@mozilla.org/zipwriter;1"].createInstance(
    Ci.nsIZipWriter
  );
  // PR_RDWR | PR_CREATE_FILE | PR_TRUNCATE
  writer.open(xpi, 0x04 | 0x08 | 0x20);
  const manifest = dir.clone();
  manifest.append("chrome.manifest");
  writer.addEntryFile(
    "chrome.manifest",
    Ci.nsIZipWriter.COMPRESSION_NONE,
    manifest,
    false
  );
  const content = dir.clone();
  content.append("content");
  content.append("a.txt");
  writer.addEntryFile(
    "content/a.txt",
    Ci.nsIZipWriter.COMPRESSION_NONE,
    content,
    false
  );
  writer.close();

  const url = `chrome://${name}/content/a.txt`;
  cm.addBootstrappedManifestLocation(xpi);
  Assert.equal(
    convertChromeURL(url),
    `jar:${Services.io.newFileURI(xpi).spec}!/content/a.txt`
  );

  cm.removeBootstrappedManifestLocation(xpi);
  Assert.throws(() => convertChromeURL(url), /NS_ERROR/);
});
