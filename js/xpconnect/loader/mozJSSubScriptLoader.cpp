/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozJSSubScriptLoader.h"
#include "js/experimental/JSStencil.h"
#include "mozJSModuleLoader.h"
#include "mozJSLoaderUtils.h"

#include "nsIURI.h"
#include "nsIIOService.h"
#include "nsIChannel.h"
#include "nsIInputStream.h"
#include "nsNetCID.h"
#include "nsNetUtil.h"

#include "jsapi.h"
#include "jsfriendapi.h"
#include "xpcprivate.h"                   // xpc::OptionsBase
#include "js/CompilationAndEvaluation.h"  // JS::Compile
#include "js/CompileOptions.h"  // JS::ReadOnlyCompileOptions, JS::DecodeOptions
#include "js/EnvironmentChain.h"  // JS::EnvironmentChain
#include "js/friend/JSMEnvironment.h"  // JS::ExecuteInJSMEnvironment, JS::IsJSMEnvironment
#include "js/SourceText.h"             // JS::Source{Ownership,Text}
#include "js/Wrapper.h"

#include "mozilla/ContentPrincipal.h"
#include "mozilla/ExtensionPolicyService.h"
#include "mozilla/dom/ScriptLoader.h"
#include "mozilla/ProfilerLabels.h"
#include "mozilla/ProfilerMarkers.h"
#include "mozilla/ScriptPreloader.h"
#include "mozilla/StaticPrefs_security.h"
#include "mozilla/SystemPrincipal.h"
#include "mozilla/scache/StartupCache.h"
#include "mozilla/scache/StartupCacheUtils.h"
#include "mozilla/Utf8.h"  // mozilla::Utf8Unit
#include "mozilla/Encoding.h"
#include "mozilla/Latin1.h"
#include "mozilla/dom/ScriptSettings.h"
#include "nsContentUtils.h"
#include "nsContentSecurityUtils.h"
#include "nsIClassInfoImpl.h"
#include "nsIObserver.h"
#include "nsIPrincipal.h"
#include "nsIStreamLoader.h"
#include "nsString.h"

using namespace mozilla::scache;
using namespace JS;
using namespace xpc;
using namespace mozilla;
using namespace mozilla::dom;

class MOZ_STACK_CLASS LoadSubScriptOptions : public OptionsBase {
 public:
  explicit LoadSubScriptOptions(JSContext* cx = xpc_GetSafeJSContext(),
                                JSObject* options = nullptr)
      : OptionsBase(cx, options), target(cx), charset(VoidString()) {}

  virtual bool Parse() override {
    return ParseObject("target", &target) &&
           ParseString("charset", charset) &&
           ParseBoolean("ignoreCache", &ignoreCache) &&
           ParseBoolean("wantReturnValue", &wantReturnValue) &&
           ParseBoolean("allowUnsafeURL", &allowUnsafeURL);
  }

  RootedObject target;
  nsString charset;
  bool ignoreCache = false;
  bool wantReturnValue = false;
  bool allowUnsafeURL = false;
};

/* load() error msgs, XXX localize? */
#define LOAD_ERROR_NOSERVICE "Error creating IO Service."
#define LOAD_ERROR_NOURI "Error creating URI (invalid URL scheme?)"
#define LOAD_ERROR_NOSTREAM "Error opening input stream (invalid filename?)"
#define LOAD_ERROR_NOCONTENT "ContentLength not available (not a local URL?)"
#define LOAD_ERROR_BADCHARSET "Error converting to specified charset"
#define LOAD_ERROR_NOSPEC "Failed to get URI spec.  This is bad."
#define LOAD_ERROR_CONTENTTOOBIG "ContentLength is too large"

mozJSSubScriptLoader::mozJSSubScriptLoader() = default;

mozJSSubScriptLoader::~mozJSSubScriptLoader() = default;

NS_IMPL_CLASSINFO(mozJSSubScriptLoader, nullptr, 0, MOZ_JSSUBSCRIPTLOADER_CID)
// Class info lists the 52 interface first, so script reaches the 52
// loadSubScript, which also takes a charset.
NS_IMPL_ISUPPORTS_CI(mozJSSubScriptLoader, mozIJSSubScriptLoader,
                     mozIJSSubScriptLoader153)

#define JSSUB_CACHE_PREFIX(aScopeType, aCompilationTarget) \
  "jssubloader/" aScopeType "/" aCompilationTarget

static void SubscriptCachePath(JSContext* cx, nsIURI* uri,
                               JS::HandleObject targetObj, bool wantReturnValue,
                               nsACString& cachePath,
                               scache::ResourceType* aResourceType) {
  // StartupCache must distinguish between non-syntactic vs global when
  // computing the cache key, and between scripts compiled for their
  // completion value and the others.
  if (!JS_IsGlobalObject(targetObj)) {
    if (wantReturnValue) {
      PathifyURI(JSSUB_CACHE_PREFIX("non-syntactic", "script-rval"), uri,
                 cachePath, aResourceType);
    } else {
      PathifyURI(JSSUB_CACHE_PREFIX("non-syntactic", "script"), uri, cachePath,
                 aResourceType);
    }
  } else if (wantReturnValue) {
    PathifyURI(JSSUB_CACHE_PREFIX("global", "script-rval"), uri, cachePath,
               aResourceType);
  } else {
    PathifyURI(JSSUB_CACHE_PREFIX("global", "script"), uri, cachePath,
               aResourceType);
  }
}

static void ReportError(JSContext* cx, const nsACString& msg) {
  NS_ConvertUTF8toUTF16 ucMsg(msg);

  RootedValue exn(cx);
  if (xpc::NonVoidStringToJsval(cx, ucMsg, &exn)) {
    JS_SetPendingException(cx, exn);
  }
}

static void ReportError(JSContext* cx, const char* origMsg, nsIURI* uri) {
  if (!uri) {
    ReportError(cx, nsDependentCString(origMsg));
    return;
  }

  nsAutoCString spec;
  nsresult rv = uri->GetSpec(spec);
  if (NS_FAILED(rv)) {
    spec.AssignLiteral("(unknown)");
  }

  nsAutoCString msg(origMsg);
  msg.AppendLiteral(": ");
  msg.Append(spec);
  ReportError(cx, msg);
}

static bool EvalStencil(JSContext* cx, HandleObject targetObj,
                        HandleObject loadScope, MutableHandleValue retval,
                        nsIURI* uri, bool wantReturnValue,
                        bool storeIntoStartupCache, bool storeIntoPreloadCache,
                        JS::Stencil* stencil) {
  MOZ_ASSERT(!js::IsWrapper(targetObj));

  JS::InstantiateOptions options;
  JS::RootedScript script(cx,
                          JS::InstantiateGlobalStencil(cx, options, stencil));
  if (!script) {
    return false;
  }

  if (JS_IsGlobalObject(targetObj)) {
    if (!JS_ExecuteScript(cx, script, retval)) {
      return false;
    }
  } else if (JS::IsJSMEnvironment(targetObj)) {
    if (!JS::ExecuteInJSMEnvironment(cx, script, targetObj)) {
      return false;
    }
    retval.setUndefined();
  } else {
    JS::EnvironmentChain envChain(cx, JS::SupportUnscopables::No);
    if (!envChain.append(targetObj)) {
      return false;
    }
    if (!loadScope) {
      // A null loadScope means we are cross-realm. In this case, we should
      // check the target isn't in the JSM loader shared-global or we will
      // contaminate all JSMs in the realm.
      //
      // NOTE: If loadScope is already a shared-global JSM, we can't
      // determine which JSM the target belongs to and have to assume it
      // is in our JSM.
#ifdef MOZ_DIAGNOSTIC_ASSERT_ENABLED
      JSObject* targetGlobal = JS::GetNonCCWObjectGlobal(targetObj);
      MOZ_DIAGNOSTIC_ASSERT(
          !mozJSModuleLoader::Get()->IsLoaderGlobal(targetGlobal),
          "Don't load subscript into target in a shared-global JSM");
#endif
      if (!JS_ExecuteScript(cx, envChain, script, retval)) {
        return false;
      }
    } else if (JS_IsGlobalObject(loadScope)) {
      if (!JS_ExecuteScript(cx, envChain, script, retval)) {
        return false;
      }
    } else {
      MOZ_ASSERT(JS::IsJSMEnvironment(loadScope));
      if (!JS::ExecuteInJSMEnvironment(cx, script, loadScope, envChain)) {
        return false;
      }
      retval.setUndefined();
    }
  }

  JSAutoRealm rar(cx, targetObj);
  if (!JS_WrapValue(cx, retval)) {
    return false;
  }

  if (script && (storeIntoStartupCache || storeIntoPreloadCache)) {
    nsAutoCString cachePath;
    scache::ResourceType resourceType;
    SubscriptCachePath(cx, uri, targetObj, wantReturnValue, cachePath,
                       &resourceType);

    nsCString uriStr;
    if (storeIntoPreloadCache && NS_SUCCEEDED(uri->GetSpec(uriStr))) {
      ScriptPreloader::GetSingleton().NoteStencil(uriStr, cachePath, stencil);
    }

    if (storeIntoStartupCache) {
      JSAutoRealm ar(cx, script);
      WriteCachedStencil(StartupCache::GetSingleton(), cachePath, cx, stencil);
    }
  }

  return true;
}

bool mozJSSubScriptLoader::ReadStencil(
    JS::Stencil** stencilOut, nsIURI* uri, JSContext* cx,
    const JS::ReadOnlyCompileOptions& options, nsIIOService* serv,
    bool useCompilationScope, const nsAString& charset, bool* decodedAsUTF8) {
  // We create a channel and call SetContentType, to avoid expensive MIME type
  // lookups (bug 632490).
  nsCOMPtr<nsIChannel> chan;
  nsCOMPtr<nsIInputStream> instream;
  nsresult rv;
  rv = NS_NewChannel(getter_AddRefs(chan), uri,
                     nsContentUtils::GetSystemPrincipal(),
                     nsILoadInfo153::SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL,
                     nsIContentPolicy::TYPE_OTHER,
                     nullptr,  // nsICookieJarSettings
                     nullptr,  // PerformanceStorage
                     nullptr,  // aLoadGroup
                     nullptr,  // aCallbacks
                     nsIRequest::LOAD_NORMAL, serv);

  if (NS_SUCCEEDED(rv)) {
    chan->SetContentType("application/javascript"_ns);
    rv = chan->Open(getter_AddRefs(instream));
  }

  if (NS_FAILED(rv)) {
    ReportError(cx, LOAD_ERROR_NOSTREAM, uri);
    return false;
  }

  int64_t len = -1;

  rv = chan->GetContentLength(&len);
  if (NS_FAILED(rv)) {
    ReportError(cx, LOAD_ERROR_NOCONTENT, uri);
    return false;
  }

  if (len > INT32_MAX) {
    ReportError(cx, LOAD_ERROR_CONTENTTOOBIG, uri);
    return false;
  }

  nsCString buf;
  rv = NS_ReadInputStreamToString(instream, buf, len);
  NS_ENSURE_SUCCESS(rv, false);

  if (len < 0) {
    len = buf.Length();
  }

  Maybe<JSAutoRealm> ar;

  // Note that when using the ScriptPreloader cache with loadSubScript, there
  // will be a side-effect of keeping the global that the script was compiled
  // for alive. See note above in EvalScript().
  //
  // This will compile the script in XPConnect compilation scope. When the
  // script is evaluated, it will be cloned into the target scope to be
  // executed, avoiding leaks on the first session when we don't have a
  // startup cache.
  if (useCompilationScope) {
    ar.emplace(cx, xpc::CompilationScope());
  }

  // Firefox 52 decoded the script with the given charset, and read it as
  // Latin-1 without one; scripts without a charset that are valid UTF-8 are
  // read as UTF-8.
  RefPtr<JS::Stencil> stencil;
  Span<const char> bytes(buf.get(), size_t(len));
  *decodedAsUTF8 = charset.IsVoid() && IsUtf8(bytes);
  if (*decodedAsUTF8) {
    JS::SourceText<Utf8Unit> srcBuf;
    if (!srcBuf.init(cx, buf.get(), len, JS::SourceOwnership::Borrowed)) {
      return false;
    }
    stencil = JS::CompileGlobalScriptToStencil(cx, options, srcBuf);
  } else {
    nsAutoString chars;
    if (charset.IsVoid()) {
      if (!chars.SetLength(len, fallible)) {
        JS_ReportOutOfMemory(cx);
        return false;
      }
      ConvertLatin1toUtf16(bytes,
                           Span<char16_t>(chars.BeginWriting(), chars.Length()));
    } else {
      const Encoding* encoding = Encoding::ForLabel(charset);
      if (!encoding) {
        encoding = WINDOWS_1252_ENCODING;
      }
      nsresult decodeRv =
          std::get<0>(encoding->Decode(AsBytes(bytes), chars));
      if (NS_FAILED(decodeRv)) {
        ReportError(cx, LOAD_ERROR_BADCHARSET, uri);
        return false;
      }
    }

    JS::SourceText<char16_t> srcBuf;
    if (!srcBuf.init(cx, chars.get(), chars.Length(),
                     JS::SourceOwnership::Borrowed)) {
      return false;
    }
    stencil = JS::CompileGlobalScriptToStencil(cx, options, srcBuf);
  }
  stencil.forget(stencilOut);
  return *stencilOut;
}

NS_IMETHODIMP
mozJSSubScriptLoader::LoadSubScript(const nsAString& url, HandleValue target,
                                    JSContext* cx, MutableHandleValue retval) {
  /*
   * Loads a local url, referring to UTF-8-encoded data, and evals it into the
   * current cx.  Synchronous. ChromeUtils.compileScript() should be used for
   * async loads.
   *   url: The url to load.  Must be local so that it can be loaded
   *        synchronously.
   *   targetObj: Optional object to eval the script onto (defaults to context
   *              global)
   *   returns: Whatever jsval the script pointed to by the url returns.
   * Should ONLY (O N L Y !) be called from JavaScript code.
   */
  LoadSubScriptOptions options(cx);
  options.target = target.isObject() ? &target.toObject() : nullptr;
  return DoLoadSubScriptWithOptions(url, options, cx, retval);
}

NS_IMETHODIMP
mozJSSubScriptLoader::LoadSubScript(const nsAString& url, HandleValue target,
                                    const nsAString& charset, JSContext* cx,
                                    MutableHandleValue retval) {
  // As in Firefox 52, the script's completion value is returned.
  LoadSubScriptOptions options(cx);
  options.target = target.isObject() ? &target.toObject() : nullptr;
  options.charset = charset;
  options.wantReturnValue = true;
  return DoLoadSubScriptWithOptions(url, options, cx, retval);
}

NS_IMETHODIMP
mozJSSubScriptLoader::LoadSubScriptWithOptions(const nsAString& url,
                                               HandleValue optionsVal,
                                               JSContext* cx,
                                               MutableHandleValue retval) {
  if (!optionsVal.isObject()) {
    return NS_ERROR_INVALID_ARG;
  }

  // Firefox 52 returned the script's completion value unless told otherwise.
  LoadSubScriptOptions options(cx, &optionsVal.toObject());
  options.wantReturnValue = true;
  if (!options.Parse()) {
    return NS_ERROR_INVALID_ARG;
  }

  return DoLoadSubScriptWithOptions(url, options, cx, retval);
}

static bool CheckAllowedURI(JSContext* aCx, bool aAllowUnsafe, nsIURI* aURI) {
  // Trusted schemes like moz-src: are always ok.
  if (nsContentSecurityUtils::IsTrustedScheme(aURI)) {
    return true;
  }

  // Firefox 52 also loaded any local file (file:, or jar: inside one).
  nsCOMPtr<nsIURI> innerURI = NS_GetInnermostURI(aURI);
  if (innerURI && NS_URISchemeIs(innerURI, "file")) {
    return true;
  }

  if (aAllowUnsafe || StaticPrefs::security_allow_unsafe_subscript_loads()) {
    // TODO(Bug 1976115) experiment_apis scripts are run from jar:file: URL
    // instead of moz-extension:-URL
    if (NS_URISchemeIs(aURI, "file") || NS_URISchemeIs(aURI, "jar")) {
      return true;
    }

    // TODO(Bug 1974691) Don't load subscripts from un-privileged moz-extension:
    if (NS_URISchemeIs(aURI, "moz-extension")) {
      return true;
    }
  }

  ReportError(aCx, "Trying to load untrusted URI.", aURI);
  return false;
}

nsresult mozJSSubScriptLoader::DoLoadSubScriptWithOptions(
    const nsAString& url, LoadSubScriptOptions& options, JSContext* cx,
    MutableHandleValue retval) {
  nsresult rv = NS_OK;
  RootedObject targetObj(cx);
  RootedObject loadScope(cx);
  mozJSModuleLoader* loader = mozJSModuleLoader::Get();
  loader->FindTargetObject(cx, &loadScope);

  if (options.target) {
    targetObj = options.target;
  } else {
    targetObj = loadScope;
  }

  targetObj = JS_FindCompilationScope(cx, targetObj);
  if (!targetObj || !loadScope) {
    return NS_ERROR_FAILURE;
  }

  MOZ_ASSERT(!js::IsWrapper(targetObj), "JS_FindCompilationScope must unwrap");

  if (js::GetNonCCWObjectRealm(loadScope) !=
      js::GetNonCCWObjectRealm(targetObj)) {
    loadScope = nullptr;
  }

  /* load up the url.  From here on, failures are reflected as ``custom''
   * js exceptions */
  nsCOMPtr<nsIURI> uri;
  nsAutoCString uriStr;
  nsAutoCString scheme;

  // Figure out who's calling us
  JS::AutoFilename filename;
  if (!JS::DescribeScriptedCaller(&filename, cx)) {
    // No scripted frame means we don't know who's calling, bail.
    return NS_ERROR_FAILURE;
  }

  JSAutoRealm ar(cx, targetObj);

  nsCOMPtr<nsIIOService> serv = do_GetService(NS_IOSERVICE_CONTRACTID);
  if (!serv) {
    ReportError(cx, nsLiteralCString(LOAD_ERROR_NOSERVICE));
    return NS_OK;
  }

  NS_LossyConvertUTF16toASCII asciiUrl(url);
  const nsDependentCSubstring profilerUrl =
      Substring(asciiUrl, 0, std::min(size_t(128), asciiUrl.Length()));
  AUTO_PROFILER_LABEL_DYNAMIC_NSCSTRING_NONSENSITIVE(
      "mozJSSubScriptLoader::DoLoadSubScriptWithOptions", OTHER, profilerUrl);
  AUTO_PROFILER_MARKER_TEXT("SubScript", JS,
                            MarkerOptions(MarkerStack::Capture(),
                                          MarkerInnerWindowIdFromJSContext(cx)),
                            profilerUrl);

  // Make sure to explicitly create the URI, since we'll need the
  // canonicalized spec.
  rv = NS_NewURI(getter_AddRefs(uri), asciiUrl);
  if (NS_FAILED(rv)) {
    ReportError(cx, nsLiteralCString(LOAD_ERROR_NOURI));
    return NS_OK;
  }

  rv = uri->GetSpec(uriStr);
  if (NS_FAILED(rv)) {
    ReportError(cx, nsLiteralCString(LOAD_ERROR_NOSPEC));
    return NS_OK;
  }

  if (!CheckAllowedURI(cx, options.allowUnsafeURL, uri)) {
    return NS_OK;
  }

  // Suppress caching if we're compiling as content
  bool useCompilationScope = false;
  auto* principal = BasePrincipal::Cast(GetObjectPrincipal(targetObj));
  bool isSystem = principal->Is<SystemPrincipal>();
  if (!isSystem && principal->Is<ContentPrincipal>()) {
    nsAutoCString scheme;
    principal->GetScheme(scheme);

    // We want to enable caching for scripts with Activity Stream's
    // codebase URLs.
    if (scheme.EqualsLiteral("about")) {
      nsAutoCString filePath;
      principal->GetFilePath(filePath);

      useCompilationScope = filePath.EqualsLiteral("home") ||
                            filePath.EqualsLiteral("newtab") ||
                            filePath.EqualsLiteral("welcome");
      isSystem = true;
    }
  }
  // A charset other than UTF-8 makes a different script from the same file.
  bool ignoreCache =
      options.ignoreCache || !isSystem || !options.charset.IsVoid();

  StartupCache* cache = ignoreCache ? nullptr : StartupCache::GetSingleton();

  nsAutoCString cachePath;
  scache::ResourceType resourceType;
  SubscriptCachePath(cx, uri, targetObj, options.wantReturnValue, cachePath,
                     &resourceType);

  JS::DecodeOptions decodeOptions;
  ScriptPreloader::FillDecodeOptionsForCachedStencil(decodeOptions);

  // Skip all caching for scripts not from omni.ja to avoid serving stale
  // bytecode when JAR files from built-in add-ons installed in the profile
  // directory are updated.
  bool shouldUseCache =
      !ignoreCache && (resourceType == scache::ResourceType::Gre ||
                       resourceType == scache::ResourceType::App);

  RefPtr<JS::Stencil> stencil;
  if (shouldUseCache) {
    if (!options.wantReturnValue) {
      // NOTE: If we need the return value, we cannot use ScriptPreloader.
      stencil = ScriptPreloader::GetSingleton().GetCachedStencil(
          cx, decodeOptions, cachePath);
    }
    if (!stencil && cache) {
      rv = ReadCachedStencil(cache, cachePath, cx, decodeOptions,
                             getter_AddRefs(stencil));
      if (NS_FAILED(rv) || !stencil) {
        JS_ClearPendingException(cx);
      }
    }
  }

  bool storeIntoStartupCache = false;
  bool cacheable = true;
  if (!stencil) {
    // Store into startup cache only when the script isn't come from any cache.
    storeIntoStartupCache = cache && shouldUseCache;

    JS::CompileOptions compileOptions(cx);
    ScriptPreloader::FillCompileOptionsForCachedStencil(compileOptions);
    compileOptions.setFileAndLine(uriStr.get(), 1);
    compileOptions.setNonSyntacticScope(!JS_IsGlobalObject(targetObj));

    if (options.wantReturnValue) {
      compileOptions.setNoScriptRval(false);
    }

    if (!ReadStencil(getter_AddRefs(stencil), uri, cx, compileOptions, serv,
                     useCompilationScope, options.charset, &cacheable)) {
      return NS_OK;
    }
    storeIntoStartupCache = storeIntoStartupCache && cacheable;

#ifdef DEBUG
    // The above shouldn't touch any options for instantiation.
    JS::InstantiateOptions instantiateOptions(compileOptions);
    instantiateOptions.assertDefault();
#endif
  }

  // As a policy choice, we don't store scripts that want return values
  // into the preload cache.
  bool storeIntoPreloadCache =
      shouldUseCache && cacheable && !options.wantReturnValue;

  (void)EvalStencil(cx, targetObj, loadScope, retval, uri,
                    options.wantReturnValue, storeIntoStartupCache,
                    storeIntoPreloadCache, stencil);
  return NS_OK;
}

/*
 * Firefox 52's precompileScript: loads the script asynchronously, compiles it
 * into the startup cache for a later loadSubScript into a global, and then
 * notifies the observer with 'script-precompiled' whatever the outcome.
 */
class ScriptPrecompiler final : public nsIStreamLoaderObserver {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISTREAMLOADEROBSERVER

  ScriptPrecompiler(nsIObserver* aObserver, nsIURI* aURI)
      : mObserver(aObserver), mURI(aURI) {}

  void SendObserverNotification() {
    mObserver->Observe(mURI, "script-precompiled", nullptr);
  }

 private:
  ~ScriptPrecompiler() = default;

  void Compile(const uint8_t* aData, uint32_t aLength);

  nsCOMPtr<nsIObserver> mObserver;
  nsCOMPtr<nsIURI> mURI;
};

NS_IMPL_ISUPPORTS(ScriptPrecompiler, nsIStreamLoaderObserver)

void ScriptPrecompiler::Compile(const uint8_t* aData, uint32_t aLength) {
  const char* chars = reinterpret_cast<const char*>(aData);
  StartupCache* cache = StartupCache::GetSingleton();
  if (!cache || !IsUtf8(Span<const char>(chars, aLength))) {
    return;
  }

  dom::AutoJSAPI jsapi;
  if (!jsapi.Init(xpc::CompilationScope())) {
    return;
  }
  JSContext* cx = jsapi.cx();
  RootedObject global(cx, xpc::CompilationScope());

  nsAutoCString cachePath;
  scache::ResourceType resourceType;
  SubscriptCachePath(cx, mURI, global, /* wantReturnValue = */ true, cachePath,
                     &resourceType);
  if (resourceType != scache::ResourceType::Gre &&
      resourceType != scache::ResourceType::App) {
    return;
  }

  nsAutoCString spec;
  if (NS_FAILED(mURI->GetSpec(spec))) {
    return;
  }

  JS::CompileOptions options(cx);
  ScriptPreloader::FillCompileOptionsForCachedStencil(options);
  options.setFileAndLine(spec.get(), 1);
  options.setNoScriptRval(false);

  JS::SourceText<Utf8Unit> srcBuf;
  if (!srcBuf.init(cx, chars, aLength, JS::SourceOwnership::Borrowed)) {
    return;
  }
  RefPtr<JS::Stencil> stencil =
      JS::CompileGlobalScriptToStencil(cx, options, srcBuf);
  if (stencil) {
    WriteCachedStencil(cache, cachePath, cx, stencil);
  }
}

NS_IMETHODIMP
ScriptPrecompiler::OnStreamComplete(nsIStreamLoader* aLoader,
                                    nsISupports* aContext, nsresult aStatus,
                                    uint32_t aLength, const uint8_t* aString) {
  if (NS_SUCCEEDED(aStatus) && aLength) {
    Compile(aString, aLength);
  }
  SendObserverNotification();
  return NS_OK;
}

NS_IMETHODIMP
mozJSSubScriptLoader::PrecompileScript(nsIURI* aURI, nsIPrincipal52* aPrincipal,
                                       nsIObserver* aObserver) {
  NS_ENSURE_ARG(aURI);
  NS_ENSURE_ARG(aObserver);

  nsCOMPtr<nsIPrincipal> principal = do_QueryInterface(aPrincipal);
  if (!principal) {
    principal = nsContentUtils::GetSystemPrincipal();
  }

  RefPtr<ScriptPrecompiler> loadObserver =
      new ScriptPrecompiler(aObserver, aURI);
  nsCOMPtr<nsIStreamLoader153> loader;
  nsresult rv = NS_NewStreamLoader(
      getter_AddRefs(loader), aURI, loadObserver, principal,
      nsILoadInfo153::SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL,
      nsIContentPolicy::TYPE_OTHER);
  if (NS_FAILED(rv)) {
    loadObserver->SendObserverNotification();
  }
  return NS_OK;
}
