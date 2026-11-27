// Firefox 52 guarded catch clauses, accepted only under legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("try {} catch (e if e) {}"), SyntaxError);

const g = newGlobal({ legacyChromeSyntax: true });

g.eval(`
function classify(value) {
  try {
    throw value;
  } catch (e if e === 1) {
    return "one";
  } catch (e if typeof e == "string") {
    return "string " + e;
  } catch (e) {
    return "other " + e;
  }
}

function rethrows(value) {
  try {
    throw value;
  } catch (e if e === 1) {
    return "one";
  }
  return "not reached";
}

function renamed(value) {
  var log = [];
  try {
    throw value;
  } catch (a if a === 1) {
    log.push("a");
  } catch (b if b === 2) {
    log.push("b " + b);
  } catch (c) {
    log.push("c " + c);
  }
  return log.join();
}

function guardSeesBinding() {
  var seen;
  try {
    throw { code: 7 };
  } catch (ex if (seen = ex.code) > 5) {
    return seen;
  }
}

function withFinally(value, log) {
  try {
    throw value;
  } catch (e if e === 1) {
    log.push("caught");
  } finally {
    log.push("finally");
  }
}

function inLazyInner() {
  return (function () {
    try {
      throw 3;
    } catch (e if e > 2) {
      return "lazy";
    }
  })();
}

function* inGenerator() {
  try {
    yield 1;
    throw 2;
  } catch (e if e === 2) {
    yield "caught";
  }
}
`);

assertEq(g.classify(1), "one");
assertEq(g.classify("x"), "string x");
assertEq(g.classify(5), "other 5");

const obj = new g.Error("kept");
let caught;
try {
  g.rethrows(obj);
} catch (e) {
  caught = e;
}
assertEq(caught, obj);
assertThrowsValue(() => g.rethrows(9), 9);
assertEq(g.rethrows(1), "one");

assertEq(g.renamed(1), "a");
assertEq(g.renamed(2), "b 2");
assertEq(g.renamed(3), "c 3");

assertEq(g.guardSeesBinding(), 7);

const log = [];
g.withFinally(1, log);
assertEq(log.join(), "caught,finally");
log.length = 0;
assertThrowsValue(() => g.withFinally(2, log), 2);
assertEq(log.join(), "finally");

assertEq(g.inLazyInner(), "lazy");
assertEq([...g.inGenerator()].join(), "1,caught");

// A guarded clause followed by an unguarded catch with another name, then
// a catch after the unguarded one is still a syntax error.
assertThrowsInstanceOf(
  () => g.eval("try {} catch (e) {} catch (f) {}"),
  g.SyntaxError
);
