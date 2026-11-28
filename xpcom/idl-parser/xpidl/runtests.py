#!/usr/bin/env python
#
# Any copyright is dedicated to the Public Domain.
# http://creativecommons.org/publicdomain/zero/1.0/
#
# Unit tests for xpidl.py

import json
import os
import sys

# Hack: the first entry in sys.path is the directory containing the script.
# This messes things up because that directory is the xpidl module, and that
# which conflicts with the xpidl submodule in the imports further below.
sys.path.pop(0)

import unittest

import mozunit

from xpidl import header, jsonxpt, rust, rust_macros, typescript, xpidl


class TestParser(unittest.TestCase):
    def setUp(self):
        self.p = xpidl.IDLParser()

    def testEmpty(self):
        i = self.p.parse("", filename="f")
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertEqual([], i.productions)

    def testForwardInterface(self):
        i = self.p.parse("interface foo;", filename="f")
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Forward))
        self.assertEqual("foo", i.productions[0].name)

    def testInterface(self):
        i = self.p.parse("[uuid(abc)] interface foo {};", filename="f")
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Interface))
        self.assertEqual("foo", i.productions[0].name)

    def testAttributes(self):
        i = self.p.parse(
            "[scriptable, builtinclass, function, uuid(abc)] interface foo {};",
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Interface))
        iface = i.productions[0]
        self.assertEqual("foo", iface.name)
        self.assertTrue(iface.attributes.scriptable)
        self.assertTrue(iface.attributes.builtinclass)
        self.assertTrue(iface.attributes.function)

        i = self.p.parse("[uuid(abc)] interface foo {};", filename="f")
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Interface))
        iface = i.productions[0]
        self.assertEqual("foo", iface.name)
        self.assertFalse(iface.attributes.scriptable)

    def testMethod(self):
        i = self.p.parse(
            """[uuid(abc)] interface foo {
void bar();
};""",
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Interface))
        iface = i.productions[0]
        m = iface.members[0]
        self.assertTrue(isinstance(m, xpidl.Method))
        self.assertEqual("bar", m.name)
        self.assertEqual(xpidl.TypeId("void"), m.type)

    def testMethodParams(self):
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [uuid(abc)] interface foo : nsISupports {
          long bar(in long a, in float b, [array] in long c);
        };""",
            filename="f",
        )
        i.resolve([], self.p, {})
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[1], xpidl.Interface))
        iface = i.productions[1]
        m = iface.members[0]
        self.assertTrue(isinstance(m, xpidl.Method))
        self.assertEqual("bar", m.name)
        self.assertEqual(xpidl.TypeId("long"), m.type)
        self.assertEqual(3, len(m.params))
        self.assertEqual(xpidl.TypeId("long"), m.params[0].type)
        self.assertEqual("in", m.params[0].paramtype)
        self.assertEqual(xpidl.TypeId("float"), m.params[1].type)
        self.assertEqual("in", m.params[1].paramtype)
        self.assertEqual(xpidl.TypeId("long"), m.params[2].type)
        self.assertEqual("in", m.params[2].paramtype)
        self.assertTrue(isinstance(m.params[2].realtype, xpidl.LegacyArray))
        self.assertEqual("int32_t", m.params[2].realtype.type.name)

    def testAttribute(self):
        i = self.p.parse(
            """[uuid(abc)] interface foo {
attribute long bar;
};""",
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        self.assertTrue(isinstance(i.productions[0], xpidl.Interface))
        iface = i.productions[0]
        a = iface.members[0]
        self.assertTrue(isinstance(a, xpidl.Attribute))
        self.assertEqual("bar", a.name)
        self.assertEqual(xpidl.TypeId("long"), a.type)

    def testOverloadedVirtual(self):
        i = self.p.parse(
            """
        [scriptable, uuid(00000000-0000-0000-0000-000000000000)] interface nsISupports {};
        [uuid(abc)] interface foo : nsISupports {
          attribute long bar;
          void getBar();
        };""",
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        i.resolve([], self.p, {})

        class FdMock:
            def write(self, s):
                pass

        try:
            header.print_header(i, FdMock(), filename="f", relpath="f")
            self.assertTrue(False, "Header printing failed to fail")
        except Exception as e:
            self.assertEqual(
                e.args[0],
                "Unexpected overloaded virtual method GetBar in interface foo",
            )

    def testNotISupports(self):
        i = self.p.parse(
            """
        [uuid(abc)] interface foo {};
        """,
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        try:
            i.resolve([], self.p, {})
            self.assertTrue(
                False, "Must check that interfaces inherit from nsISupports"
            )
        except xpidl.IDLError as e:
            self.assertEqual(e.args[0], "Interface 'foo' must inherit from nsISupports")

    def testParentlessWithMethodRejected(self):
        i = self.p.parse(
            """
        [uuid(abc)] interface foo { const long A = 1; void bar(); };
        """,
            filename="f",
        )
        with self.assertRaises(xpidl.IDLError) as cm:
            i.resolve([], self.p, {})
        self.assertEqual(
            cm.exception.args[0], "Interface 'foo' must inherit from nsISupports"
        )

    def testParentlessConstOnly(self):
        # Firefox 52's nsICache: a parentless interface holding constants.
        i = self.p.parse(
            """
        typedef long nsCacheAccessMode;
        [scriptable, uuid(d6c67f38-b39a-4582-8a48-4c4f8a56dfd0)]
        interface nsICache {
          const nsCacheAccessMode ACCESS_READ = 1;
          const unsigned long NO_EXPIRATION_TIME = 0xFFFFFFFF;
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})

        class FdMock:
            def __init__(self):
                self.data = ""

            def write(self, s):
                self.data += s

        fd = FdMock()
        header.print_header(i, fd, filename="f", relpath="f")
        self.assertIn("class NS_NO_VTABLE nsICache {", fd.data)
        self.assertIn("NS_INLINE_DECL_STATIC_IID(NS_ICACHE_IID)", fd.data)
        self.assertIn("ACCESS_READ = 1", fd.data)
        self.assertIn("NO_EXPIRATION_TIME = 4294967295U", fd.data)

        fd = FdMock()
        rust.print_rust_bindings(i, fd, "f")
        self.assertIn("pub enum nsICache {}", fd.data)
        self.assertIn("pub const IID: nsIID = nsID(0xd6c67f38,", fd.data)
        self.assertIn("pub const ACCESS_READ: nsCacheAccessMode = 1;", fd.data)
        self.assertIn("pub const NO_EXPIRATION_TIME: u32 = 4294967295;", fd.data)
        self.assertNotIn("nsICacheVTable", fd.data)
        self.assertNotIn("RefCounted", fd.data)

        fd = FdMock()
        rust_macros.print_rust_macros_bindings(i, fd, "f")
        self.assertNotIn("nsICache", fd.data)

        typelib = {t["name"]: t for t in jsonxpt.build_typelib(i)}["nsICache"]
        self.assertIsNone(typelib["parent"])
        self.assertEqual(typelib["methods"], [])
        self.assertEqual(
            [(c["name"], c["type"]["tag"], c["value"]) for c in typelib["consts"]],
            [("ACCESS_READ", "TD_INT32", 1), ("NO_EXPIRATION_TIME", "TD_UINT32", 4294967295)],
        )

    def testBuiltinClassParent(self):
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [scriptable, builtinclass, uuid(abc)] interface foo : nsISupports {};
        [scriptable, uuid(def)] interface bar : foo {};
        """,
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        try:
            i.resolve([], self.p, {})
            self.assertTrue(
                False, "non-builtinclasses can't inherit from builtinclasses"
            )
        except xpidl.IDLError as e:
            self.assertEqual(
                e.args[0],
                "interface 'bar' is not builtinclass but derives from builtinclass 'foo'",
            )

    def testPtrsizedNativeOnScriptable(self):
        # By-value custom natives make the typelib mark the interface
        # builtinclass (xptcall can't stub them for script), unless the native
        # is [ptrsized]; Firefox 52 declared both without builtinclass.
        source = """
        [scriptable, uuid(aaa)] interface nsISupports {};
        %s native fun(fun);
        [scriptable, uuid(abc)] interface foo : nsISupports {
          [noscript] void m(in fun f);
        };
        """
        for marker, builtin in (("[ptrsized]", False), ("", True)):
            i = self.p.parse(source % marker, filename="f")
            i.resolve([], self.p, {})
            flags = {t["name"]: t["flags"] for t in jsonxpt.build_typelib(i)}
            self.assertEqual("builtinclass" in flags["foo"], builtin)

    def testNoscriptInterface(self):
        # Firefox 52's [noscript] on an interface means "not scriptable": the
        # typelib records it flagged nonscriptable, with its methods hidden.
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [noscript, uuid(abc)] interface foo : nsISupports { void m(); };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})
        foo = {t["name"]: t for t in jsonxpt.build_typelib(i)}["foo"]
        self.assertIn("nonscriptable", foo["flags"])
        self.assertEqual([m["flags"] for m in foo["methods"]], [["hidden"]])

    def testNonScriptableInterfaceType(self):
        # Firefox 52 scriptable members take non-scriptable interface types
        # (nsIDOMEventListener.handleEvent takes nsIDOMEvent): the typelib
        # records both, and the type names the non-scriptable interface.
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [builtinclass, uuid(abc)] interface nsIEvent : nsISupports {
          const long C = 1;
          readonly attribute long a;
        };
        [scriptable, function, uuid(def)] interface nsIListener : nsISupports {
          void handle(in nsIEvent e);
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})
        typelib = {t["name"]: t for t in jsonxpt.build_typelib(i)}
        event = typelib["nsIEvent"]
        self.assertEqual(event["flags"], ["builtinclass", "nonscriptable"])
        self.assertEqual([c["name"] for c in event["consts"]], ["C"])
        self.assertEqual(
            [(m["name"], m["flags"]) for m in event["methods"]],
            [("a", ["getter", "hidden", "hasretval"])],
        )
        listener = typelib["nsIListener"]
        self.assertEqual(listener["flags"], ["function"])
        self.assertEqual(listener["needs_scriptable"], [])
        (handle,) = listener["methods"]
        self.assertEqual(handle["flags"], [])
        self.assertEqual(
            handle["params"][0]["type"], {"tag": "TD_INTERFACE_TYPE", "name": "nsIEvent"}
        )

    def testDeprecated(self):
        # Firefox 52 IDL marks interfaces, methods and attributes [deprecated].
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [scriptable, deprecated, uuid(abc)] interface foo : nsISupports {
          [deprecated] void m();
          [deprecated] attribute long a;
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})
        self.assertEqual(i.namemap["foo"].namemap["m"].kind, "method")

    def testDOMStringConversions52(self):
        # Firefox 52's [Null(...)] and [Undefined(...)] are accepted and
        # validated on attributes and parameters.
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [ref, astring] native DOMString(ignored);
        [uuid(abc)] interface foo : nsISupports {
          [Null(Stringify)] attribute DOMString a;
          [Undefined(Empty)] attribute DOMString b;
          boolean m([Null(Stringify)] in DOMString s,
                    [Undefined(Null)] in DOMString t);
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})
        self.assertEqual(i.namemap["foo"].namemap["m"].kind, "method")
        for member in (
            "[Null(Bogus)] attribute DOMString a;",
            "void m([Undefined(Stringify)] in DOMString s);",
        ):
            with self.assertRaises(xpidl.IDLError):
                self.p.parse(
                    """
                [uuid(abc)] interface foo : nsISupports { %s };
                """
                    % member,
                    filename="f",
                )

    def testScriptableNotXPCOM(self):
        # notxpcom/nostdcall members are allowed without builtinclass (Firefox
        # 52 declared them so), but the typelib marks the interface and its
        # children builtinclass so XPCWrappedJS can't implement them.
        for member in (
            "[notxpcom] void method2();",
            "[notxpcom] attribute nsISomeInterface attrib;",
            "[nostdcall] void method3();",
        ):
            i = self.p.parse(
                """
            interface nsISomeInterface;
            [scriptable, uuid(aaa)] interface nsISupports {
              [notxpcom, nostdcall] unsigned long AddRef();
            };
            [scriptable, uuid(abc)] interface nsIScriptableWithNotXPCOM : nsISupports {
              %s
            };
            [scriptable, uuid(def)] interface nsIChild : nsIScriptableWithNotXPCOM {};
            [scriptable, uuid(fed)] interface nsIPlain : nsISupports {};
            """
                % member,
                filename="f",
            )
            i.resolve([], self.p, {})
            flags = {t["name"]: t["flags"] for t in jsonxpt.build_typelib(i)}
            self.assertIn("builtinclass", flags["nsIScriptableWithNotXPCOM"])
            self.assertIn("builtinclass", flags["nsIChild"])
            self.assertNotIn("builtinclass", flags["nsIPlain"])

    def testCppVirtualMembers(self):
        # A trailing %{C++ block may declare virtuals (Firefox 52's
        # nsIWeakReference); anywhere else, or in a base, it would shift slots.
        base = """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [scriptable, uuid(abc)] interface foo : nsISupports {
          %s
        };
        """
        trailing = "void m();\n%{C++\nvirtual int X() = 0;\n%}"
        i = self.p.parse(base % trailing, filename="f")
        i.resolve([], self.p, {})

        leading = "%{C++\nvirtual int X() = 0;\n%}\nvoid m();"
        i = self.p.parse(base % leading, filename="f")
        with self.assertRaises(xpidl.IDLError) as e:
            i.resolve([], self.p, {})
        self.assertIn("cannot declare a C++ `virtual` member", e.exception.args[0])

        derived = (base % trailing) + (
            "[scriptable, uuid(def)] interface bar : foo {};"
        )
        i = self.p.parse(derived, filename="f")
        with self.assertRaises(xpidl.IDLError) as e:
            i.resolve([], self.p, {})
        self.assertIn("derives from 'foo'", e.exception.args[0])

    def testUndefinedConst(self):
        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [scriptable, uuid(abc)] interface foo : nsISupports {
          const unsigned long X = Y + 1;
        };
        """,
            filename="f",
        )
        self.assertTrue(isinstance(i, xpidl.IDL))
        try:
            i.resolve([], self.p, {})
            self.assertTrue(False, "Must detect undefined symbols")
        except xpidl.IDLError as e:
            self.assertEqual(e.args[0], ("cannot find symbol 'Y'"))

    def testCEnumTypedefConst(self):
        # Firefox 52's nsIContentPolicyBase declares its TYPE_* constants as
        # `const nsContentPolicyType`, which 153 typedefs to a cenum.
        i = self.p.parse(
            """
        [scriptable, uuid(00000000-0000-0000-c000-000000000046)]
        interface nsISupports {};
        [scriptable, uuid(7c2f1a52-3b8e-4f0c-9d6a-1e2b3c4d5e6f)]
        interface foo : nsISupports {
          cenum kind : 8 { A = 1, B = 2 };
        };
        typedef foo_kind kindType;
        [scriptable, uuid(8d3e2b63-4c9f-4a1d-8e7b-2f3c4d5e6f70)]
        interface bar : nsISupports {
          const kindType X = 2;
          const unsigned long Y = 3;
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})

        class FdMock:
            def __init__(self):
                self.data = ""

            def write(self, s):
                self.data += s

        fd = FdMock()
        header.print_header(i, fd, filename="f", relpath="f")
        self.assertIn("static constexpr foo::kind X = foo::kind(2);", fd.data)
        self.assertIn("Y = 3U", fd.data)

        consts = {t["name"]: t["consts"] for t in jsonxpt.build_typelib(i)}["bar"]
        self.assertEqual(
            [(c["name"], c["type"]["tag"], c["value"]) for c in consts],
            [("X", "TD_UINT8", 2), ("Y", "TD_UINT32", 3)],
        )

        fd = FdMock()
        rust.print_rust_bindings(i, fd, "f")
        self.assertIn("pub const X: u8 = 2;", fd.data)

        i = self.p.parse(
            """
        [scriptable, uuid(aaa)] interface nsISupports {};
        [scriptable, uuid(abc)] interface foo : nsISupports {
          cenum kind : 8 { A = 1 };
        };
        typedef foo_kind kindType;
        [scriptable, uuid(def)] interface bar : nsISupports {
          const kindType X = 256;
        };
        """,
            filename="f",
        )
        with self.assertRaises(xpidl.IDLError) as e:
            i.resolve([], self.p, {})
        self.assertIn("must fit within uint8_t", e.exception.args[0])

    def testCxxRenamedInterfaces(self):
        # A restored 52 interface listed in CXX_RENAMED_INTERFACES is C++/Rust
        # nsIFoo52 and its 153 twin is C++/Rust nsIFoo; the typelib keeps the
        # IDL names.
        self.assertIn("nsIPrincipal", xpidl.CXX_RENAMED_INTERFACES)
        i = self.p.parse(
            """
        [scriptable, uuid(00000000-0000-0000-c000-000000000046)]
        interface nsISupports {};
        interface nsIPrincipal153;
        [scriptable, uuid(3da7b133-f1a0-4de9-a2bc-5c49014c1077)]
        interface nsIPrincipal : nsISupports {
          boolean equals(in nsIPrincipal other);
          %{C++
          inline bool Equals(nsIPrincipal* aOther) { return !!aOther; }
          %}
        };
        [scriptable, uuid(f75f502d-79fd-48be-a079-e5a7b8f80c8b)]
        interface nsIPrincipal153 : nsISupports {
          cenum kind : 8 { A = 1 };
          boolean equals(in nsIPrincipal153 other);
          nsIPrincipal153_kind getKind();
        };
        [scriptable, uuid(5b0c3c2e-8f61-4d55-9e0b-2a4e1f6d7c80)]
        interface user : nsIPrincipal153 {
          void take(in nsIPrincipal153 a, in nsIPrincipal b);
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})

        class FdMock:
            def __init__(self):
                self.data = ""

            def write(self, s):
                self.data += s

        fd = FdMock()
        header.print_header(i, fd, filename="f", relpath="f")
        h = fd.data
        self.assertIn("class nsIPrincipal; /* forward declaration */", h)
        self.assertIn("#define NS_IPRINCIPAL52_IID", h)
        self.assertIn("class nsIPrincipal52 : public nsISupports", h)
        self.assertIn("#define NS_DECL_NSIPRINCIPAL52 ", h)
        self.assertIn("#define NS_FORWARD_NSIPRINCIPAL52(_to) ", h)
        self.assertIn("Equals(nsIPrincipal52 *other, bool *_retval)", h)
        self.assertIn(
            "#define nsIPrincipal nsIPrincipal52\nclass nsIPrincipal52", h
        )
        self.assertIn("#undef nsIPrincipal\n", h)
        self.assertIn("#define NS_IPRINCIPAL_IID", h)
        self.assertIn("class NS_NO_VTABLE nsIPrincipal : public nsISupports", h)
        self.assertIn("#define NS_DECL_NSIPRINCIPAL ", h)
        self.assertIn("Equals(nsIPrincipal *other, bool *_retval)", h)
        self.assertIn("GetKind(nsIPrincipal::kind *_retval)", h)
        self.assertIn("class NS_NO_VTABLE user : public nsIPrincipal", h)
        self.assertIn("Take(nsIPrincipal *a, nsIPrincipal52 *b)", h)

        typelib = {t["name"]: t for t in jsonxpt.build_typelib(i)}
        self.assertEqual(
            typelib["nsIPrincipal"]["uuid"], "3da7b133-f1a0-4de9-a2bc-5c49014c1077"
        )
        self.assertEqual(
            typelib["nsIPrincipal153"]["uuid"], "f75f502d-79fd-48be-a079-e5a7b8f80c8b"
        )
        self.assertEqual(typelib["user"]["parent"], "nsIPrincipal153")
        take = typelib["user"]["methods"][0]
        self.assertEqual(
            [p["type"]["name"] for p in take["params"]],
            ["nsIPrincipal153", "nsIPrincipal"],
        )

        fd = FdMock()
        rust.print_rust_bindings(i, fd, "f")
        r = fd.data
        self.assertIn("pub struct nsIPrincipal52 {", r)
        self.assertIn("pub struct nsIPrincipal52VTable {", r)
        self.assertIn("pub struct nsIPrincipal {", r)
        self.assertIn("pub __base: nsIPrincipalVTable,", r)
        self.assertIn("this: *const user, a: *const nsIPrincipal, b: *const nsIPrincipal52", r)
        self.assertNotIn("nsIPrincipal153 {", r)

        fd = FdMock()
        rust_macros.print_rust_macros_bindings(i, fd, "f")
        self.assertIn('name: "nsIPrincipal52",', fd.data)
        self.assertIn('base: Some("nsIPrincipal"),', fd.data)

    def testCxxRenamedMembersAndTwinCData(self):
        # A 52 block's method listed in CXX_RENAMED_MEMBERS gets another C++
        # name; the %{C++ code of a 52 block whose 153 twin is declared in the
        # same file sees the mapped 52 interface names.
        i = self.p.parse(
            """
        [scriptable, uuid(00000000-0000-0000-c000-000000000046)]
        interface nsISupports {};
        interface nsIPrincipal;
        interface nsIPrincipal153;
        [scriptable, uuid(6e5f2c4a-7a46-4c1b-9a2b-6f3c5a7d8e91)]
        interface nsILoadInfo : nsISupports {
          [noscript, notxpcom, nostdcall, binaryname(TriggeringPrincipal)]
          nsIPrincipal binaryTriggeringPrincipal();
          %{C++
          inline bool Has(nsIPrincipal* aP) { return !!aP; }
          %}
        };
        [scriptable, uuid(7a6f3d5b-8b57-4d2c-8b3c-7a4d6b8e9fa2)]
        interface nsILoadInfo153 : nsILoadInfo {
          [noscript, notxpcom, nostdcall, binaryname(TriggeringPrincipal)]
          nsIPrincipal153 binaryTriggeringPrincipal153();
        };
        """,
            filename="f",
        )
        i.resolve([], self.p, {})

        class FdMock:
            def __init__(self):
                self.data = ""

            def write(self, s):
                self.data += s

        fd = FdMock()
        header.print_header(i, fd, filename="f", relpath="f")
        h = fd.data
        self.assertIn("virtual nsIPrincipal52 * TriggeringPrincipal52(void) = 0;", h)
        self.assertIn("virtual nsIPrincipal * TriggeringPrincipal(void) = 0;", h)
        self.assertIn("#define nsIPrincipal nsIPrincipal52\nclass nsILoadInfo", h)
        self.assertEqual(h.count("#define nsIPrincipal nsIPrincipal52\n"), 1)

        typelib = {t["name"]: t for t in jsonxpt.build_typelib(i)}
        self.assertEqual(
            typelib["nsILoadInfo"]["methods"][0]["name"], "binaryTriggeringPrincipal"
        )


class TestTypescript(unittest.TestCase):
    """A few basic smoke tests for typescript generation."""

    dir = os.path.dirname(__file__)
    src = os.path.join(dir, "..", "..", "..")

    # We use the xpctest.xpt *.idl files from:
    tests_dir = os.path.join(src, "js/xpconnect/tests/idl")
    files = [
        "xpctest_attributes.idl",
        "xpctest_bug809674.idl",
        "xpctest_cenums.idl",
        "xpctest_interfaces.idl",
        "xpctest_params.idl",
        "xpctest_returncode.idl",
        "xpctest_utils.idl",
    ]

    fixtures = os.path.join(dir, "fixtures")
    inc_dirs = [os.path.join(src, "xpcom/base")]

    def setUp(self):
        self.parser = xpidl.IDLParser()

    def test_d_json(self):
        mods = []
        for file in self.files:
            path = os.path.join(self.tests_dir, file)
            idl = self.parser.parse(open(path).read(), path)
            idl.resolve(self.inc_dirs, self.parser, {})
            mods.append(typescript.ts_source(idl))

        # Add a trailing newline, so that it matches the additional newline
        # in xpctest.d.json. This makes it simpler for editors which automatically
        # add a newline.
        result = json.dumps(mods, indent=2, sort_keys=True) + "\n"
        expected = open(os.path.join(self.fixtures, "xpctest.d.json")).read()
        self.assertEqual(result, expected, "types data json does not match")


if __name__ == "__main__":
    mozunit.main(runwith="unittest")
