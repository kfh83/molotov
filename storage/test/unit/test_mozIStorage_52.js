/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The restored 52 storage interfaces next to their 153 twins.

function newDBFile(name) {
  let file = Services.dirsvc.get("ProfD", Ci.nsIFile);
  file.append(name);
  if (file.exists()) {
    file.remove(false);
  }
  return file;
}

function openAsync52(store, options = null) {
  return new Promise((resolve, reject) => {
    Services.storage.openAsyncDatabase(store, options, (status, db) => {
      if (Components.isSuccessCode(status)) {
        resolve(db.QueryInterface(Ci.mozIStorageAsyncConnection));
      } else {
        reject(new Components.Exception("open failed", status));
      }
    });
  });
}

function asyncClose(db) {
  return new Promise(resolve => db.asyncClose(resolve));
}

function statementCallback(resolve, reject) {
  return {
    handleResult() {},
    handleError(error) {
      reject(new Error(error.message));
    },
    handleCompletion(reason) {
      if (reason == Ci.mozIStorageStatementCallback.REASON_FINISHED) {
        resolve();
      } else {
        reject(new Error("completion reason " + reason));
      }
    },
  };
}

add_setup(function () {
  do_get_profile();
});

add_task(function test_iids() {
  const iids52 = {
    mozIStorageAsyncConnection: "{8bfd34d5-4ddf-4e4b-89dd-9b14f33534c6}",
    mozIStorageAsyncStatement: "{52e49370-3b2e-4a27-a3fc-79e20ad4056b}",
    mozIStorageBaseStatement: "{16ca67aa-1325-43e2-aac7-859afd1590b2}",
    mozIStorageBindingParams: "{2d09f42f-966e-4663-b4b3-b0c8676bf2bf}",
    mozIStorageConnection: "{4aa2ac47-8d24-4004-9b31-ec0bd85f0cc3}",
    mozIStorageService: "{07b6b2f5-6d97-47b4-9584-e65bc467fe9e}",
    mozIStorageStatement: "{5f567c35-6c32-4140-828c-683ea49cfd3a}",
    mozIStorageVacuumParticipant: "{8f367508-1d9a-4d3f-be0c-ac11b6dd7dbf}",
  };
  for (let [name, iid] of Object.entries(iids52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153 exists");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153 has its own IID");
  }

  // 153-only constants live on the twins.
  Assert.equal(Ci.mozIStorageService.OPEN_SHARED, undefined);
  Assert.equal(Ci.mozIStorageService153.OPEN_SHARED, 1);
  Assert.equal(Ci.mozIStorageAsyncConnection.TRANSACTION_DEFERRED, undefined);
  Assert.equal(Ci.mozIStorageAsyncConnection153.TRANSACTION_DEFAULT, -1);
  Assert.equal(Ci.mozIStorageConnection.TRANSACTION_DEFERRED, 0);
  Assert.equal(Ci.mozIStorageConnection.TRANSACTION_IMMEDIATE, 1);
  Assert.equal(Ci.mozIStorageConnection.TRANSACTION_EXCLUSIVE, 2);
});

add_task(function test_service_twins() {
  let service = Cc["@mozilla.org/storage/service;1"].getService(
    Ci.mozIStorageService
  );
  Assert.ok(service instanceof Ci.mozIStorageService153);
  Assert.equal(typeof service.backupDatabaseFile, "function");
  Assert.equal(typeof service.openAsyncDatabase153, "function");

  // The 153 form accepts every 52 call (optional trailing arguments).
  let mem = service.openSpecialDatabase("memory");
  Assert.ok(mem instanceof Ci.mozIStorageConnection);
  Assert.ok(mem instanceof Ci.mozIStorageConnection153);
  mem.close();
});

add_task(async function test_connection_and_statement_twins() {
  let conn = Services.storage.openDatabase(newDBFile("test_52_twins.sqlite"));
  Assert.ok(conn instanceof Ci.mozIStorageConnection);
  Assert.ok(conn instanceof Ci.mozIStorageAsyncConnection);
  Assert.ok(conn instanceof Ci.mozIStorageConnection153);
  Assert.ok(conn instanceof Ci.mozIStorageAsyncConnection153);

  // Class info flattens both twins onto the wrapper.
  Assert.equal(typeof conn.beginTransactionAs, "function");
  Assert.equal(typeof conn.createAggregateFunction, "function");
  Assert.equal(typeof conn.executeAsync153, "function");
  Assert.equal(typeof conn.interrupt, "function");
  Assert.ok("variableLimit" in conn);

  conn.executeSimpleSQL("CREATE TABLE t (v INTEGER, b BLOB)");
  let stmt = conn.createStatement("SELECT 1");
  Assert.ok(stmt instanceof Ci.mozIStorageStatement);
  Assert.ok(stmt instanceof Ci.mozIStorageBaseStatement);
  Assert.ok(stmt instanceof Ci.mozIStorageBindingParams);
  Assert.ok(stmt instanceof Ci.mozIStorageStatement153);
  Assert.ok(stmt instanceof Ci.mozIStorageBindingParams153);
  Assert.equal(typeof stmt.getVariant, "function");
  Assert.equal(typeof stmt.bindInt32Parameter, "function");
  Assert.ok(stmt.executeStep());
  Assert.equal(stmt.getVariant(0), 1);
  stmt.finalize();

  let astmt = conn.createAsyncStatement("SELECT 1");
  Assert.ok(astmt instanceof Ci.mozIStorageAsyncStatement);
  Assert.ok(astmt instanceof Ci.mozIStorageAsyncStatement153);
  Assert.equal(typeof astmt.bindBlobByName153, "function");
  let params = astmt.newBindingParamsArray().newBindingParams();
  Assert.ok(params instanceof Ci.mozIStorageBindingParams);
  Assert.ok(params instanceof Ci.mozIStorageBindingParams153);
  Assert.equal(typeof params.bindBlobByIndex153, "function");
  astmt.finalize();
  // Finalizing an async statement starts the async thread, so (as in 52)
  // close() would fail with NS_ERROR_UNEXPECTED; asyncClose() is required.
  await asyncClose(conn);
});

add_task(function test_transactions_and_deprecated_binders() {
  let conn = Services.storage.openDatabase(newDBFile("test_52_tx.sqlite"));
  conn.executeSimpleSQL("CREATE TABLE t (v INTEGER, b BLOB)");

  Assert.ok(!conn.transactionInProgress);
  conn.beginTransactionAs(Ci.mozIStorageConnection.TRANSACTION_IMMEDIATE);
  Assert.ok(conn.transactionInProgress);
  Assert.throws(() => conn.beginTransactionAs(0), /NS_ERROR_FAILURE/);
  conn.commitTransaction();
  Assert.ok(!conn.transactionInProgress);

  let stmt = conn.createStatement("SELECT ?1, ?2");
  stmt.bindInt32Parameter(0, 5);
  stmt.bindStringParameter(1, "five");
  Assert.ok(stmt.executeStep());
  Assert.equal(stmt.getInt32(0), 5);
  Assert.equal(stmt.getString(1), "five");
  stmt.finalize();

  // 52 bindBlobByName(name, array, length) and 153 bindBlobByName153.
  stmt = conn.createStatement("INSERT INTO t (v, b) VALUES (:v, :b)");
  stmt.bindByName("v", 1);
  stmt.bindBlobByName("b", [1, 2, 3], 3);
  stmt.execute();
  stmt.bindByName("v", 2);
  stmt.bindBlobByName153("b", [4, 5]);
  stmt.execute();
  stmt.bindByName("v", 3);
  stmt.bindBlobParameter(1, [6], 1);
  stmt.execute();
  stmt.finalize();

  stmt = conn.createStatement("SELECT hex(b) FROM t ORDER BY v");
  let hex = [];
  while (stmt.executeStep()) {
    hex.push(stmt.getUTF8String(0));
  }
  stmt.finalize();
  Assert.deepEqual(hex, ["010203", "0405", "06"]);
  conn.close();
});

add_task(function test_aggregate_function() {
  let conn = Services.storage.openDatabase(newDBFile("test_52_agg.sqlite"));
  conn.executeSimpleSQL("CREATE TABLE t (v INTEGER)");
  conn.executeSimpleSQL("INSERT INTO t (v) VALUES (1), (2), (3)");

  let sum = 0;
  let aggregate = {
    QueryInterface: ChromeUtils.generateQI(["mozIStorageAggregateFunction"]),
    onStep(args) {
      sum += args.getInt32(0);
    },
    onFinal() {
      let result = sum;
      sum = 0;
      return result;
    },
  };
  conn.createAggregateFunction("js_sum", 1, aggregate);
  // The same instance can't be registered twice (it keeps state).
  Assert.throws(
    () => conn.createAggregateFunction("js_sum2", 1, aggregate),
    /NS_ERROR_FAILURE/
  );

  let stmt = conn.createStatement("SELECT js_sum(v) FROM t");
  Assert.ok(stmt.executeStep());
  Assert.equal(stmt.getInt32(0), 6);
  stmt.finalize();

  // Clones get the aggregate too.
  let clone = conn.clone(true);
  stmt = clone.createStatement("SELECT js_sum(v) FROM t");
  Assert.ok(stmt.executeStep());
  Assert.equal(stmt.getInt32(0), 6);
  stmt.finalize();
  clone.close();

  conn.removeFunction("js_sum");
  Assert.throws(
    () => conn.createStatement("SELECT js_sum(v) FROM t"),
    /NS_ERROR_FAILURE/
  );
  conn.close();
});

add_task(function test_backupDatabaseFile() {
  let file = newDBFile("test_52_backup_src.sqlite");
  let conn = Services.storage.openDatabase(file);
  conn.executeSimpleSQL("CREATE TABLE t (v INTEGER)");
  conn.close();

  for (let name of ["test_52_backup.sqlite", "test_52_backup-1.sqlite"]) {
    let stale = file.parent.clone();
    stale.append(name);
    if (stale.exists()) {
      stale.remove(false);
    }
  }

  let backup = Services.storage.backupDatabaseFile(
    file,
    "test_52_backup.sqlite"
  );
  Assert.ok(backup.exists());
  Assert.equal(backup.leafName, "test_52_backup.sqlite");

  let second = Services.storage.backupDatabaseFile(
    file,
    "test_52_backup.sqlite",
    file.parent
  );
  Assert.ok(second.exists());
  Assert.equal(second.leafName, "test_52_backup-1.sqlite");

  let copy = Services.storage.openDatabase(second);
  Assert.ok(copy.tableExists("t"));
  copy.close();
});

add_task(async function test_openAsyncDatabase_52() {
  let adb = await openAsync52(newDBFile("test_52_async.sqlite"));
  Assert.ok(adb instanceof Ci.mozIStorageAsyncConnection153);
  Assert.equal(typeof adb.executeAsync153, "function");

  let s1 = adb.createAsyncStatement("CREATE TABLE a (v INTEGER)");
  let s2 = adb.createAsyncStatement("INSERT INTO a (v) VALUES (1)");
  await new Promise((resolve, reject) =>
    adb.executeAsync([s1, s2], 2, statementCallback(resolve, reject))
  );
  let s3 = adb.createAsyncStatement("INSERT INTO a (v) VALUES (2)");
  await new Promise((resolve, reject) =>
    adb.executeAsync153([s3], statementCallback(resolve, reject))
  );

  // A script-implemented 52 statement is accepted as a 52 statement but
  // rejected by the engine, which only runs its own statements.
  let jsStatement = {
    QueryInterface: ChromeUtils.generateQI([
      "mozIStorageAsyncStatement",
      "mozIStorageBaseStatement",
      "mozIStorageBindingParams",
    ]),
    finalize() {},
  };
  Assert.equal(
    jsStatement.QueryInterface(Ci.mozIStorageAsyncStatement),
    jsStatement
  );
  Assert.throws(
    () => adb.executeAsync([jsStatement], 1, null),
    /NS_ERROR_UNEXPECTED/
  );
  Assert.throws(() => adb.executeAsync153([jsStatement]), /NS_ERROR/);

  for (let s of [s1, s2, s3]) {
    s.finalize();
  }
  await asyncClose(adb);

  // 52 options: shared and growthIncrement.
  let bag = Cc["@mozilla.org/hash-property-bag;1"].createInstance(
    Ci.nsIWritablePropertyBag2
  );
  bag.setPropertyAsBool("shared", true);
  bag.setPropertyAsInt32("growthIncrement", 32768);
  let file = newDBFile("test_52_async_opts.sqlite");
  adb = await openAsync52(file, bag);
  await asyncClose(adb);

  let memBag = Cc["@mozilla.org/hash-property-bag;1"].createInstance(
    Ci.nsIWritablePropertyBag2
  );
  memBag.setPropertyAsInt32("growthIncrement", 32768);
  Assert.throws(
    () => Services.storage.openAsyncDatabase("memory", memBag, () => {}),
    /NS_ERROR_ILLEGAL_VALUE|NS_ERROR_INVALID_ARG/
  );

  adb = await openAsync52("memory");
  await asyncClose(adb);
});
