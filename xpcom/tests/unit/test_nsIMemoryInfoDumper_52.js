// nsIMemoryInfoDumper is declared as in Firefox 52; the later
// dumpMemoryReportsToNamedFile lives on nsIMemoryInfoDumper153 as
// dumpMemoryReportsToNamedFile153, which the same service implements.

function reportsFile(name) {
  const file = do_get_tempdir();
  file.append(name);
  return file;
}

add_task(async function test_memoryInfoDumper_52() {
  const dumper = Cc["@mozilla.org/memory-info-dumper;1"].getService(
    Ci.nsIMemoryInfoDumper
  );
  Assert.equal(
    Ci.nsIMemoryInfoDumper.number,
    "{48541b74-47ee-4a62-9557-7f4b809bda5c}"
  );
  Assert.ok("dumpMemoryReportsToNamedFile" in dumper);
  Assert.ok(!("dumpMemoryReportsToNamedFile153" in dumper));

  const file52 = reportsFile("memory-reports-52.json.gz");
  await new Promise(resolve =>
    dumper.dumpMemoryReportsToNamedFile(file52.path, resolve, null, false)
  );
  Assert.ok(file52.exists());
  Assert.greater(file52.fileSize, 0);

  const dumper153 = dumper.QueryInterface(Ci.nsIMemoryInfoDumper153);
  Assert.notEqual(
    Ci.nsIMemoryInfoDumper153.number,
    Ci.nsIMemoryInfoDumper.number
  );
  const file153 = reportsFile("memory-reports-153.json.gz");
  await new Promise(resolve =>
    dumper153.dumpMemoryReportsToNamedFile153(
      file153.path,
      resolve,
      null,
      false,
      false
    )
  );
  Assert.ok(file153.exists());
  Assert.greater(file153.fileSize, 0);
});
