/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsINotificationStorage and nsINotificationStorageCallback are declared as
// in Firefox 52; later versions' declarations live on the 153 twins, which
// the same storage implements.

add_task(async function test_notification_storage_52() {
  Assert.equal(
    Ci.nsINotificationStorage.number,
    "{17f85e52-fe57-440e-9ba1-5c312ca02b95}"
  );
  Assert.equal(
    Ci.nsINotificationStorageCallback.number,
    "{c1622232-259c-43b0-b52e-89c39dcd9796}"
  );
  Assert.notEqual(
    Ci.nsINotificationStorage153.number,
    Ci.nsINotificationStorage.number
  );

  const storage = Cc["@mozilla.org/memoryNotificationStorage;1"].getService(
    Ci.nsINotificationStorage
  );
  Assert.ok(storage.canPut("https://example.com"));

  storage.put(
    "https://example.com",
    "id52",
    "title52",
    "ltr",
    "en",
    "body52",
    "tag52",
    "",
    "alert52",
    "data52",
    "",
    ""
  );

  const handled = await new Promise(resolve => {
    const seen = [];
    storage.get("https://example.com", "tag52", {
      QueryInterface: ChromeUtils.generateQI(["nsINotificationStorageCallback"]),
      handle(id, title, dir, lang, body, tag, icon, data) {
        seen.push({ id, title, body, tag, data });
      },
      done() {
        resolve(seen);
      },
    });
  });
  Assert.equal(handled.length, 1);
  Assert.equal(handled[0].id, "id52");
  Assert.equal(handled[0].title, "title52");
  Assert.equal(handled[0].data, "data52");

  const storage153 = storage.QueryInterface(Ci.nsINotificationStorage153);
  const entry = await storage153.getById("https://example.com", "id52");
  Assert.equal(entry.body, "body52");
  await storage153.delete("https://example.com", "id52");
});
