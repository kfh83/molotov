// Firefox 52 expression closures, accepted only under legacyChromeSyntax.

load(libdir + "asserts.js");

assertThrowsInstanceOf(() => eval("(function (x) x * 2)"), SyntaxError);

const g = newGlobal({ legacyChromeSyntax: true });

assertEq(g.eval("(function (x) x * 2)")(21), 42);
assertEq(g.eval("function twice(x) x + x; twice(4)"), 8);
assertEq(g.eval("[1, 2, 3].map(function (n) n * n).join()"), "1,4,9");

// The body is an AssignmentExpression, so a comma ends it.
assertEq(g.eval("var pair = [function () 1, function () 2]; pair[1]()"), 2);

// Getters and setters.
assertEq(g.eval("({ get answer() 42 }).answer"), 42);
assertEq(g.eval("var o = { set v(x) this.w = x * 2 }; o.v = 5; o.w"), 10);

// `this`, `arguments` and closures behave as in ordinary functions.
assertEq(g.eval("({ k: 3, f: function () this.k }).f()"), 3);
assertEq(g.eval("(function () arguments.length)(1, 2, 3)"), 3);
assertEq(g.eval("(function (a) function (b) a + b)(1)(2)"), 3);

// Lazily compiled inner closures.
assertEq(g.eval("(function () { return function (x) x - 1; })()(10)"), 9);

// toString returns the source.
assertEq(g.eval("(function (x) x)").toString(), "function (x) x");

// Not for generators, methods, or as legacy generators.
assertThrowsInstanceOf(() => g.eval("(function* () 1)"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("({ m() 1 })"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("(class { constructor() 1 })"), g.SyntaxError);
assertThrowsInstanceOf(() => g.eval("(function () yield 1)"), g.SyntaxError);
