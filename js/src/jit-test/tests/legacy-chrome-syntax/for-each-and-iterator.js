// Firefox 52 for each, __iterator__ and for-in over legacy generators,
// accepted only under legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("for each (var x in []);"), SyntaxError);

const g = newGlobal({ legacyChromeSyntax: true });
const run = src => g.eval(`(function () { var out = []; ${src}; return out.join(); })()`);

// Plain objects: for-in gives keys, for each gives values, prototype chain
// included, non-enumerables skipped.
g.eval(`
var proto = { inherited: 3 };
var obj = Object.create(proto);
obj.a = 1;
obj.b = 2;
Object.defineProperty(obj, "hidden", { value: 9, enumerable: false });
`);
assertEq(run("for (var k in obj) out.push(k)"), "a,b,inherited");
assertEq(run("for each (var v in obj) out.push(v)"), "1,2,3");
assertEq(run("for each (let v in [5, 6]) out.push(v)"), "5,6");
assertEq(run("for each (var v in 'xy') out.push(v)"), "x,y");
assertEq(run("for each (var v in null) out.push(v)"), "");
assertEq(run("for (var k in undefined) out.push(k)"), "");

// Deleting a property not yet visited skips it, as in ordinary for-in.
assertEq(run("var o = { p: 1, q: 2 }; for (var k in o) { out.push(k); delete o.q; }"), "p");

// Targets: let per iteration, existing variables, member expressions,
// Annex B var initializers.
assertEq(run("var fs = []; for (let k in { x: 1, y: 2 }) fs.push(() => k); for (var f of fs) out.push(f())"), "x,y");
assertEq(run("var t = {}; for (t.key in { m: 1 }); out.push(t.key)"), "m");
assertEq(run("for (var i = 7 in {}); out.push(i)"), "7");

// break, continue, labels and return inside the loop.
assertEq(run("outer: for (var k in { a: 1, b: 2, c: 3 }) { if (k == 'b') continue outer; if (k == 'c') break; out.push(k); }"), "a");
assertEq(g.eval("(function () { for (var k in { a: 1, b: 2 }) return k; })()"), "a");

// __iterator__: called with keysOnly for for-in and false for for each.
g.eval(`
var custom = {
  __iterator__(keysOnly) {
    var items = keysOnly ? ["k1", "k2"] : ["v1", "v2"];
    var i = 0;
    return { next() { if (i < items.length) return items[i++]; throw StopIteration; } };
  }
};
`);
assertEq(run("for (var x in custom) out.push(x)"), "k1,k2");
assertEq(run("for each (var x in custom) out.push(x)"), "v1,v2");
assertThrowsInstanceOf(() => g.eval("for (var x in { __iterator__() { return 1; } });"), g.TypeError);

// Errors other than StopIteration propagate.
assertThrowsValue(() => g.eval(`for (var x in { __iterator__() { return { next() { throw "bad"; } }; } });`), "bad");

// Legacy generators: for-in and for each iterate yielded values lazily, and
// leaving early closes the generator.
g.eval(`
var log = [];
function count() {
  try {
    for (var i = 0; ; i++) {
      log.push("yield " + i);
      yield i;
    }
  } finally {
    log.push("closed");
  }
}
`);
assertEq(run("for (var n in count()) { out.push(n); if (n == 2) break; }"), "0,1,2");
assertEq(g.log.join(), "yield 0,yield 1,yield 2,closed");
assertEq(run("function three() { yield 'a'; yield 'b'; } for each (var n in three()) out.push(n)"), "a,b");

// Proxies: for-in does not consult __iterator__, for each does.
g.eval(`
var traps = [];
var target = { own: 1, __iterator__() { return { next() { throw StopIteration; } }; } };
var proxy = new Proxy(target, { get(t, k, r) { traps.push(String(k)); return Reflect.get(t, k, r); } });
`);
assertEq(run("for (var k in proxy) out.push(k)"), "own,__iterator__");
assertEq(g.traps.includes("__iterator__"), false);
assertEq(run("for each (var v in proxy) out.push(v)"), "");

// for each needs `in`.
assertThrowsInstanceOf(() => g.eval("for each (var x of []);"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("for each (;;);"), g.SyntaxError);

// `each` stays an ordinary identifier elsewhere.
assertEq(g.eval("var each = 4; each"), 4);
assertEq(run("for (each in { z: 1 }) out.push(each)"), "z");

// Iterator(obj, keyOnly): own enumerable keys, as [key, value] pairs or keys,
// ending in StopIteration; usable from for-in, for each and for-of.
g.eval(`var src = Object.create({ inherited: 1 }); src.p = "P"; src.q = "Q";`);
assertEq(run("var it = Iterator(src); out.push(JSON.stringify(it.next()), JSON.stringify(it.next())); try { it.next(); } catch (e) { out.push(e instanceof StopIteration); }"), '["p","P"],["q","Q"],true');
assertEq(run("for (var k in Iterator(src, true)) out.push(k)"), "p,q");
assertEq(run("for each (var [k, v] in Iterator(src)) out.push(k + v)"), "pP,qQ");
assertEq(run("for (var [k, v] of Iterator(src)) out.push(k + v)"), "pP,qQ");
assertEq(run("for (var [k, v] in new Iterator(src)) out.push(k + v)"), "pP,qQ");
assertEq(g.eval("Iterator(src) instanceof Iterator"), true);
assertEq(g.eval("Object.prototype.toString.call(Iterator(src))"), "[object Iterator]");
assertEq(g.eval("var gen = count(); Iterator(gen) === gen"), true);
assertEq(g.eval("var c = { __iterator__(keysOnly) { return { keysOnly }; } }; Iterator(c).keysOnly"), false);
assertEq(g.eval("Iterator(c, true).keysOnly"), true);
assertThrowsInstanceOf(() => g.eval("Iterator()"), g.TypeError);
assertThrowsInstanceOf(() => g.eval("Iterator(null)"), g.TypeError);

// 153's Iterator stays usable: subclasses and Iterator.from.
assertEq(g.eval("class MyIter extends Iterator { next() { return { done: true }; } } new MyIter() instanceof Iterator"), true);
assertEq(g.eval("Iterator.from([1, 2]).toArray().join()"), "1,2");

// Other realms keep 153's Iterator.
assertThrowsInstanceOf(() => Iterator({}), TypeError);
