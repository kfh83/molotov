// Firefox 52 generator comprehensions, accepted only under legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("(for (x of [1]) x)"), SyntaxError);

const g = newGlobal({ legacyChromeSyntax: true });

assertEq([...g.eval("(for (x of [1, 2, 3]) x * 2)")].join(), "2,4,6");
assertEq([...g.eval("(for (x of [1, 2, 3, 4]) if (x % 2) x)")].join(), "1,3");
assertEq(
  [...g.eval("(for (x of [1, 2]) for (y of ['a', 'b']) x + y)")].join(),
  "1a,1b,2a,2b"
);

// A star generator object, evaluated lazily.
g.eval(`
var pulled = [];
function* source() { for (var i = 0; i < 3; i++) { pulled.push(i); yield i; } }
var lazy = (for (x of source()) x + 10);
`);
assertEq(g.pulled.length, 0);
assertEq(Object.prototype.toString.call(g.lazy), "[object Generator]");
assertEq(JSON.stringify(g.lazy.next()), '{"value":10,"done":false}');
assertEq(g.pulled.join(), "0");

// `this` is the enclosing function's.
assertEq(
  [...g.eval("(function () { return (for (x of [1, 2]) x + this.k); }).call({ k: 5 })")].join(),
  "6,7"
);

// Closures see each iteration's binding; outer names stay visible.
assertEq(g.eval("var base = 100; [...(for (x of [1, 2]) () => x + base)].map(f => f()).join()"), "101,102");

// Inside lazily compiled functions.
assertEq(g.eval("(function () { return function () { return [...(for (c of 'ab') c.toUpperCase())].join(); }; })()()"), "A,B");

// As 52, `yield` and `arguments` are not allowed in the body.
assertThrowsInstanceOf(() => g.eval("(function* () { (for (x of [1]) yield x); })"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("(function () { return (for (x of [1]) arguments[0]); })"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("(for (x of [1]) x"), g.SyntaxError);

// Reflect.parse reports the 52 node shape.
const ast = g.Reflect.parse("(for (x of y) if (x) x)").body[0].expression;
assertEq(ast.type, "GeneratorExpression");
assertEq(ast.blocks.length, 2);
assertEq(ast.blocks[0].type, "ComprehensionBlock");
assertEq(ast.blocks[1].type, "ComprehensionIf");
assertEq(ast.body.name, "x");

// Ordinary parenthesized expressions are unchanged.
assertEq(g.eval("(1, 2)"), 2);
assertEq(g.eval("((a, b) => a + b)(1, 2)"), 3);
