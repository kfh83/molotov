// nsIFile, nsIDirectoryEnumerator and nsILocalFileWin are declared as in
// Firefox 52; the later declarations live on nsIFile153,
// nsIDirectoryEnumerator153 and nsILocalFileWin153, which the same objects
// implement. nsILocalFile is back as 52's empty nsIFile subinterface.

const only153 = [
  "displayName",
  "hostPath",
  "lastAccessedTime",
  "lastAccessedTimeOfLink",
  "creationTime",
  "creationTimeOfLink",
  "diskCapacity",
  "moveToFollowingLinks",
  "create153",
  "remove153",
  "directoryEntries153",
];

function newFile() {
  const file = Cc["@mozilla.org/file/local;1"].createInstance(Ci.nsIFile);
  file.initWithFile(do_get_profile());
  return file;
}

add_task(function test_iids() {
  Assert.equal(Ci.nsIFile.number, "{2fa6884a-ae65-412a-9d4c-ce6e34544ba1}");
  Assert.notEqual(Ci.nsIFile153.number, Ci.nsIFile.number);
  Assert.equal(
    Ci.nsILocalFile.number,
    "{7ba8c6ba-2ce2-48b1-bd60-4c32aac35f9c}"
  );
  Assert.equal(
    Ci.nsIDirectoryEnumerator.number,
    "{31f7f4ae-6916-4f2d-a81e-926a4e3022ee}"
  );
  Assert.notEqual(
    Ci.nsIDirectoryEnumerator153.number,
    Ci.nsIDirectoryEnumerator.number
  );
  Assert.equal(
    Ci.nsILocalFileWin.number,
    "{e7a3a954-384b-4aeb-a5f7-55626b0de9be}"
  );
  Assert.notEqual(Ci.nsILocalFileWin153.number, Ci.nsILocalFileWin.number);
});

add_task(function test_52_shape() {
  const file = newFile();
  Assert.deepEqual(
    only153.filter(n => n in file),
    []
  );
  Assert.ok("followLinks" in file);
  Assert.ok("create" in file);
  Assert.ok("directoryEntries" in file);
  file.followLinks = true;
  Assert.ok(file.followLinks);

  // macOS files implement nsILocalFileMac, which still extends nsIFile.
  if (mozinfo.os != "mac") {
    Assert.ok(file.QueryInterface(Ci.nsILocalFile) instanceof Ci.nsIFile);
  }
});

add_task(function test_52_members_work() {
  const dir = newFile();
  dir.append("nsIFile_52");
  dir.create(Ci.nsIFile.DIRECTORY_TYPE, 0o755);
  Assert.ok(dir.isDirectory());

  const child = dir.clone();
  child.append("child.txt");
  child.create(Ci.nsIFile.NORMAL_FILE_TYPE, 0o644);

  const entries = dir.directoryEntries;
  Assert.ok(entries instanceof Ci.nsISimpleEnumerator);
  Assert.ok(entries.hasMoreElements());
  const entry = entries.getNext().QueryInterface(Ci.nsIFile);
  Assert.equal(entry.leafName, "child.txt");
  Assert.ok(!entries.hasMoreElements());

  const dirEnum = dir.directoryEntries.QueryInterface(
    Ci.nsIDirectoryEnumerator
  );
  Assert.equal(dirEnum.nextFile.leafName, "child.txt");
  Assert.equal(dirEnum.nextFile, null);
  dirEnum.close();

  dir.remove(true);
  Assert.ok(!dir.exists());
});

add_task(function test_153_members_work() {
  const file153 = newFile().QueryInterface(Ci.nsIFile153);
  Assert.deepEqual(
    only153.filter(n => !(n in file153)),
    []
  );

  const nested = file153.clone();
  nested.append("nsIFile153");
  nested.append("inner");
  Assert.throws(
    () =>
      nested
        .QueryInterface(Ci.nsIFile153)
        .create153(Ci.nsIFile.DIRECTORY_TYPE, 0o755, true),
    /NS_ERROR_FILE_NOT_FOUND/
  );
  const nested153 = nested.QueryInterface(Ci.nsIFile153);
  nested153.create153(Ci.nsIFile.DIRECTORY_TYPE, 0o755, false);
  Assert.ok(nested.isDirectory());
  Assert.equal(typeof file153.displayName, "string");

  const parent153 = nested.parent.QueryInterface(Ci.nsIFile153);
  const entries = parent153.directoryEntries153;
  Assert.ok(entries instanceof Ci.nsIDirectoryEnumerator153);
  Assert.deepEqual(
    [...entries].map(f => f.leafName),
    ["inner"]
  );

  const count = { value: 0 };
  parent153.remove153(true, count);
  Assert.equal(count.value, 2);
  Assert.ok(!nested.parent.exists());
});

add_task(
  { skip_if: () => mozinfo.os != "win" },
  function test_localfilewin() {
    const file = newFile();
    const win = file.QueryInterface(Ci.nsILocalFileWin);
    Assert.ok("fileAttributesWin" in win);
    Assert.ok("setShortcut" in win);
    Assert.ok(!("readOnly" in win));
    Assert.ok(!("useDOSDevicePathSyntax" in win));
    Assert.equal(typeof win.fileAttributesWin, "number");

    const win153 = file.QueryInterface(Ci.nsILocalFileWin153);
    Assert.equal(typeof win153.readOnly, "boolean");
    Assert.ok(win153 instanceof Ci.nsIFile153);
  }
);
