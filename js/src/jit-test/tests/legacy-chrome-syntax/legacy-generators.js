// Firefox 52 legacy generators and StopIteration, accepted only under
// legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("(function () { yield 1; })"), SyntaxError);
assertEq(typeof StopIteration, "undefined");

const g = newGlobal({ legacyChromeSyntax: true });

assertEq(typeof g.StopIteration, "object");
assertEq(String(g.StopIteration), "[object StopIteration]");
assertEq(Object.isFrozen(g.StopIteration), true);

// Resolved lazily like a 52 standard class: writable, configurable, not
// enumerable, listed by getOwnPropertyNames, and gone for good once deleted.
const lazy = newGlobal({ legacyChromeSyntax: true });
assertEq(Object.getOwnPropertyNames(lazy).includes("StopIteration"), true);
const desc = Object.getOwnPropertyDescriptor(lazy, "StopIteration");
assertEq(desc.writable && desc.configurable && !desc.enumerable, true);
assertEq(delete lazy.StopIteration, true);
assertEq("StopIteration" in lazy, false);
assertEq(lazy.eval("typeof StopIteration"), "undefined");

g.eval(`
function counter(n) {
  for (var i = 0; i < n; i++) {
    var sent = yield i;
    if (sent) {
      i = sent;
    }
  }
}

function withFinally(log) {
  try {
    yield 1;
    yield 2;
  } finally {
    log.push("finally");
  }
}

function lazyOuter() {
  return (function inner() {
    yield "lazy";
  })();
}

function stopped(gen) {
  try {
    gen.next();
  } catch (e) {
    return e instanceof StopIteration;
  }
  return false;
}
`);

// A plain function object, with an ordinary .prototype.
assertEq(Object.getPrototypeOf(g.counter), g.Function.prototype);
assertEq(g.counter.prototype.constructor, g.counter);

const it = g.counter(3);
assertEq(Object.prototype.toString.call(it), "[object Generator]");
assertEq("send" in it, true);
assertEq(it.next(), 0);
assertEq(it.send(undefined), 1);
assertEq(it.next(), 2);
assertEq(g.stopped(it), true);
assertEq(g.stopped(it), true);

// send() resumes with the value.
const jump = g.counter(10);
assertEq(jump.next(), 0);
assertEq(jump.send(7), 8);

// for-of uses the iterator shim.
assertEq([...g.counter(4)].join(), "0,1,2,3");

// close() runs finally blocks; next() afterwards throws StopIteration.
const log = [];
const closing = g.withFinally(log);
assertEq(closing.next(), 1);
closing.close();
assertEq(log.join(), "finally");
assertEq(g.stopped(closing), true);
closing.close();

// throw() into a suspended generator.
const thrown = g.counter(5);
thrown.next();
assertThrowsValue(() => thrown.throw("boom"), "boom");
assertEq(g.stopped(thrown), true);

// Inner functions that are only compiled later.
assertEq(g.lazyOuter().next(), "lazy");

// StopIteration from another legacy global. `instanceof StopIteration`
// accepts any global's StopIteration (a class check, as in 52). Across
// compartments it arrives as the catching global's own object.
const catcher = g.eval(`(function (gen) {
  gen.next();
  try {
    gen.next();
  } catch (e) {
    return [e === StopIteration, e instanceof StopIteration];
  }
  return null;
})`);

const sameCompartment = newGlobal({
  legacyChromeSyntax: true,
  sameCompartmentAs: g,
});
sameCompartment.eval("function one() { yield 1; }");
assertEq(catcher(sameCompartment.one()).join(), "false,true");

const otherCompartment = newGlobal({
  legacyChromeSyntax: true,
  newCompartment: true,
});
otherCompartment.eval("function one() { yield 1; }");
assertEq(catcher(otherCompartment.one()).join(), "true,true");

// A compartment without legacy syntax keeps a plain wrapper.
const remote = otherCompartment.one();
remote.next();
let caught;
try {
  remote.next();
} catch (e) {
  caught = e;
}
assertEq(isProxy(caught), true);
assertEq(caught instanceof otherCompartment.StopIteration, true);

// Object.prototype.toString falls back to the class name, through wrappers too.
assertEq(isProxy(remote), true);
assertEq(Object.prototype.toString.call(remote), "[object Generator]");
assertEq(Object.prototype.toString.call(caught), "[object StopIteration]");
assertEq(Object.getOwnPropertySymbols(g.StopIteration).length, 1);

// Returning a value is an error, before or after the first yield.
assertThrowsInstanceOf(
  () => g.eval("(function named() { return 1; yield 2; })"),
  g.TypeError
);
assertThrowsInstanceOf(
  () => g.eval("(function () { yield 1; return 2; })"),
  g.TypeError
);
g.eval("(function () { yield 1; return; })");

// Not constructible.
assertThrowsInstanceOf(() => new g.counter(1), TypeError);

// Star generators are unchanged.
g.eval("function* star() { yield 1; return 2; }");
const s = g.star();
assertEq(JSON.stringify(s.next()), '{"value":1,"done":false}');
assertEq(JSON.stringify(s.next()), '{"value":2,"done":true}');
