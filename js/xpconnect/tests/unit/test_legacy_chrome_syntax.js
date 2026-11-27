// Firefox 52 syntax (legacy generators, conditional catch, array
// comprehensions) and StopIteration are available to system-principal code
// only.

function run_test() {
  const mod = Cu.import("resource://test/legacy_syntax.jsm", {});

  const gen = mod.counter(2);
  Assert.equal(gen.next(), 0);
  Assert.equal(gen.send(undefined), 1);
  let stop;
  try {
    gen.next();
  } catch (e) {
    stop = e;
  }
  Assert.ok(stop instanceof StopIteration);

  Assert.deepEqual(mod.evens([1, 2, 3, 4]), [2, 4]);
  Assert.equal(mod.classify(1), "number");
  Assert.equal(mod.classify("1"), "other");

  const system = Cu.Sandbox(
    Services.scriptSecurityManager.getSystemPrincipal()
  );
  Assert.equal(Cu.evalInSandbox("typeof StopIteration", system), "object");
  Assert.equal(
    Cu.evalInSandbox("[for (x of [1, 2]) x * 3].join()", system),
    "3,6"
  );

  const content = Cu.Sandbox("http://example.com/");
  Assert.equal(Cu.evalInSandbox("typeof StopIteration", content), "undefined");
  for (const source of [
    "[for (x of [1]) x]",
    "(function () { yield 1; })",
    "try {} catch (e if e) {}",
  ]) {
    Assert.throws(
      () => Cu.evalInSandbox(source, content),
      /SyntaxError/,
      source
    );
  }
}
