// nsIPersistentProperties is declared as in Firefox 52, on the 52
// nsIProperties; nsIPersistentProperties153 keeps the later declaration on
// nsIProperties153. The same objects implement both.

function run_test() {
  Assert.equal(
    Ci.nsIPersistentProperties.number,
    "{706867af-0400-4faa-beb1-0dae87308784}"
  );
  Assert.notEqual(
    Ci.nsIPersistentProperties153.number,
    Ci.nsIPersistentProperties.number
  );

  const props = Cu.createPersistentProperties();
  Assert.ok("getKeys" in props);
  Assert.ok(!("getKeys153" in props));
  Assert.ok(!("sizeOfIncludingThis" in props));

  Assert.equal(props.setStringProperty("a", "one"), "");
  Assert.equal(props.setStringProperty("a", "two"), "one");
  Assert.equal(props.getStringProperty("a"), "two");
  Assert.ok(props.has("a"));
  Assert.ok(!props.has("b"));

  const props153 = props.QueryInterface(Ci.nsIPersistentProperties153);
  Assert.ok(props153 instanceof Ci.nsIProperties153);
  props153.setStringProperty("b", "three");
  Assert.equal(props153.getStringProperty("b"), "three");

  const keys = [];
  const elements = props153.enumerate();
  while (elements.hasMoreElements()) {
    keys.push(elements.getNext().QueryInterface(Ci.nsIPropertyElement).key);
  }
  Assert.deepEqual(keys.sort(), ["a", "b"]);
  Assert.throws(
    () => props153.getKeys153(),
    e => e.result == Cr.NS_ERROR_NOT_IMPLEMENTED
  );
}
