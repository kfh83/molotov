/*
 * Test GetOutermostEnclosingFunctionOfScriptedCaller and
 * GetNearestEnclosingWithEnvironmentObjectForFunction.
 */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/Utf8.h"  // mozilla::Utf8Unit

#include "jsfriendapi.h"

#include "js/CallAndConstruct.h"
#include "js/CompilationAndEvaluation.h"  // JS::CompileFunction, JS::Evaluate
#include "js/EnvironmentChain.h"          // JS::EnvironmentChain
#include "js/PropertyAndElement.h"        // JS_DefineFunction, JS_GetElement
#include "js/SourceText.h"                // JS::Source{Ownership,Text}
#include "jsapi-tests/tests.h"
#include "util/Text.h"

static bool ProbeEnclosingWithObject(JSContext* cx, unsigned argc,
                                     JS::Value* vp) {
  JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
  JSFunction* fun = js::GetOutermostEnclosingFunctionOfScriptedCaller(cx);
  if (!fun) {
    args.rval().setNull();
    return true;
  }
  args.rval().setObject(
      *js::GetNearestEnclosingWithEnvironmentObjectForFunction(fun));
  return true;
}

BEGIN_TEST(testScriptedCallerWithEnvironment) {
  CHECK(JS_DefineFunction(cx, global, "probe", ProbeEnclosingWithObject, 0, 0));

  JS::RootedObject scopeObj(cx, JS_NewPlainObject(cx));
  CHECK(scopeObj);
  JS::EnvironmentChain envChain(cx, JS::SupportUnscopables::No);
  CHECK(envChain.append(scopeObj));

  // Direct calls, calls from nested functions and from eval inside the
  // function all find the object on the function's environment chain.
  {
    static const char src[] =
        "function inner() { return probe(); }"
        "return [probe(), inner(), eval('probe()')];";

    JS::SourceText<mozilla::Utf8Unit> srcBuf;
    CHECK(srcBuf.init(cx, src, js_strlen(src), JS::SourceOwnership::Borrowed));

    JS::CompileOptions options(cx);
    options.setFileAndLine(__FILE__, __LINE__);
    JS::RootedFunction fun(cx, JS::CompileFunction(cx, envChain, options,
                                                   nullptr, 0, nullptr, srcBuf));
    CHECK(fun);

    JS::RootedValue funVal(cx, JS::ObjectValue(*JS_GetFunctionObject(fun)));
    JS::RootedValue rval(cx);
    CHECK(JS::Call(cx, JS::UndefinedHandleValue, funVal,
                   JS::HandleValueArray::empty(), &rval));
    CHECK(rval.isObject());

    JS::RootedObject results(cx, &rval.toObject());
    JS::RootedValue elem(cx);
    for (uint32_t i = 0; i < 3; i++) {
      CHECK(JS_GetElement(cx, results, i, &elem));
      CHECK(elem.isObject());
      CHECK(&elem.toObject() == scopeObj);
    }
  }

  // A function without a with environment resolves to its global.
  {
    JS::RootedValue rval(cx);
    EVAL("(function () { return probe(); })()", &rval);
    CHECK(rval.isObject());
    CHECK(&rval.toObject() == global);
  }

  // Global code has no enclosing function.
  {
    JS::RootedValue rval(cx);
    EVAL("probe()", &rval);
    CHECK(rval.isNull());
  }

  return true;
}
END_TEST(testScriptedCallerWithEnvironment)
