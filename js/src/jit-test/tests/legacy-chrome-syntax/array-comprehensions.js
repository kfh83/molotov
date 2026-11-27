// Firefox 52 array comprehensions, accepted only under legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("[for (x of [1]) x]"), SyntaxError);

const g = newGlobal({ legacyChromeSyntax: true });

assertEq(g.eval("[for (x of [1, 2, 3]) x * 2]").join(), "2,4,6");
assertEq(g.eval("[for (x of [1, 2, 3, 4]) if (x % 2) x]").join(), "1,3");
assertEq(
  g.eval("[for (x of [1, 2]) for (y of ['a', 'b']) x + y]").join(),
  "1a,1b,2a,2b"
);
assertEq(
  g.eval("[for (x of [1, 2, 3]) if (x > 1) for (y of [x, x]) if (y < 3) y]")
    .join(),
  "2,2"
);
assertEq(g.eval("[for (x of []) x]").length, 0);
assertEq(Array.isArray(g.eval("[for (x of 'ab') x]")), true);
assertEq(Object.getPrototypeOf(g.eval("[for (x of [1]) x]")), g.Array.prototype);

// Nested comprehensions build separate arrays.
assertEq(
  JSON.stringify(g.eval("[for (x of [1, 2]) [for (y of [x, x * 10]) y]]")),
  "[[1,10],[2,20]]"
);

// Each iteration gets its own binding.
assertEq(
  g.eval("[for (x of [1, 2, 3]) () => x]").map(f => f()).join(),
  "1,2,3"
);

// The binding is scoped to the comprehension, and the iterated expression
// sees the enclosing scope.
g.eval("var x = [7, 8];");
assertEq(g.eval("[for (x of x) x + 1]").join(), "8,9");
assertEq(g.eval("x").join(), "7,8");

// Inside functions, including lazily compiled ones, `this` and `arguments`
// are the enclosing function's.
g.eval(`
function outer() {
  return function inner() {
    return [for (a of arguments) a + this.offset];
  };
}
`);
assertEq(g.outer().call({ offset: 10 }, 1, 2).join(), "11,12");

// The donor's own uses.
g.eval(`
var view = {
  cells: [{ site: "a" }, { site: "b" }],
  get sites() { return [for (cell of this.cells) cell.site]; },
};
`);
assertEq(g.view.sites.join(), "a,b");

// Inside a legacy generator, yield in the iterated expression.
g.eval(`
function gen() {
  var result = [for (x of (yield 0)) x + 1];
  yield result.join();
}
`);
const it = g.gen();
assertEq(it.next(), 0);
assertEq(it.send([1, 2]), "2,3");

// Breaking out early closes the iterator.
g.eval(`
var closed = false;
function* source() {
  try {
    yield 1;
    yield 2;
  } finally {
    closed = true;
  }
}
function throwing() {
  return [for (x of source()) (function () { if (x == 2) throw "stop"; return x; })()];
}
`);
assertThrowsValue(() => g.throwing(), "stop");
assertEq(g.closed, true);

// 52 syntax errors.
assertThrowsInstanceOf(() => g.eval("[for (let of [1]) 1]"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("[for (x in [1]) x]"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("[for (x of [1]) x"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("[for (x of [1]) x] = 1"), g.SyntaxError);

// Reflect.parse reports the 52 node shape.
const ast = g.Reflect.parse("[for (x of y) if (x) x * 2]").body[0].expression;
assertEq(ast.type, "ComprehensionExpression");
assertEq(ast.style, "modern");
assertEq(ast.filter, null);
assertEq(ast.blocks.length, 2);
assertEq(ast.blocks[0].type, "ComprehensionBlock");
assertEq(ast.blocks[0].left.name, "x");
assertEq(ast.blocks[0].right.name, "y");
assertEq(ast.blocks[0].of, true);
assertEq(ast.blocks[0].each, false);
assertEq(ast.blocks[1].type, "ComprehensionIf");
assertEq(ast.body.type, "BinaryExpression");

// Ordinary array literals are unchanged.
assertEq(g.eval("[1, , 3]").length, 3);
