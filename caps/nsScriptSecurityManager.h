/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsScriptSecurityManager_h_
#define nsScriptSecurityManager_h_

#include "nsIScriptSecurityManager.h"

#include "mozilla/Maybe.h"
#include "nsIPrincipal.h"
#include "nsCOMPtr.h"
#include "nsServiceManagerUtils.h"
#include "nsStringFwd.h"
#include "js/TypeDecls.h"

#include <stdint.h>

class nsIIOService;
class nsIStringBundle;

namespace mozilla {
class OriginAttributes;
class SystemPrincipal;
}  // namespace mozilla

namespace JS {
enum class RuntimeCode;
enum class CompilationType;
}  // namespace JS

/////////////////////////////
// nsScriptSecurityManager //
/////////////////////////////
#define NS_SCRIPTSECURITYMANAGER_CID \
  {0x7ee2a4c0, 0x4b93, 0x17d3, {0xba, 0x18, 0x00, 0x60, 0xb0, 0xf1, 0x99, 0xa2}}

class nsScriptSecurityManager final : public nsIScriptSecurityManager,
                                      public nsIScriptSecurityManager52 {
 public:
  static void Shutdown();

  NS_DEFINE_STATIC_CID_ACCESSOR(NS_SCRIPTSECURITYMANAGER_CID)

  NS_DECL_ISUPPORTS
  NS_DECL_NSISCRIPTSECURITYMANAGER

  // nsIScriptSecurityManager52 members that differ from the 153 ones.
  NS_IMETHOD CheckLoadURIWithPrincipal(nsIPrincipal52* aPrincipal, nsIURI* uri,
                                       uint32_t flags) override;
  NS_IMETHOD CheckLoadURIStrWithPrincipal(nsIPrincipal52* aPrincipal,
                                          const nsACString& uri,
                                          uint32_t flags) override;
  NS_IMETHOD GetSystemPrincipal(nsIPrincipal52** _retval) override;
  NS_IMETHOD GetAppCodebasePrincipal(nsIURI* uri, uint32_t appId,
                                     bool inMozBrowser,
                                     nsIPrincipal52** _retval) override;
  NS_IMETHOD GetLoadContextCodebasePrincipal(nsIURI* uri,
                                             nsILoadContext* loadContext,
                                             nsIPrincipal52** _retval) override;
  NS_IMETHOD GetDocShellCodebasePrincipal(nsIURI* uri, nsIDocShell* docShell,
                                          nsIPrincipal52** _retval) override;
  NS_IMETHOD GetNoAppCodebasePrincipal(nsIURI* uri,
                                       nsIPrincipal52** _retval) override;
  NS_IMETHOD GetCodebasePrincipal(nsIURI* uri,
                                  nsIPrincipal52** _retval) override;
  NS_IMETHOD CreateCodebasePrincipal(nsIURI* uri,
                                     JS::Handle<JS::Value> originAttributes,
                                     JSContext* cx,
                                     nsIPrincipal52** _retval) override;
  NS_IMETHOD CreateCodebasePrincipalFromOrigin(
      const nsACString& origin, nsIPrincipal52** _retval) override;
  NS_IMETHOD CreateNullPrincipal(JS::Handle<JS::Value> originAttributes,
                                 JSContext* cx,
                                 nsIPrincipal52** _retval) override;
  NS_IMETHOD CheckSameOriginURI(nsIURI* aSourceURI, nsIURI* aTargetURI,
                                bool reportError) override;
  NS_IMETHOD GetChannelResultPrincipal(nsIChannel* aChannel,
                                       nsIPrincipal52** _retval) override;
  virtual nsresult GetChannelResultPrincipalIfNotSandboxed(
      nsIChannel* aChannel, nsIPrincipal52** _retval) override;
  NS_IMETHOD GetChannelURIPrincipal(nsIChannel* aChannel,
                                    nsIPrincipal52** _retval) override;
  NS_IMETHOD IsSystemPrincipal(nsIPrincipal52* aPrincipal,
                               bool* _retval) override;
  NS_IMETHOD ActivateDomainPolicy(nsIDomainPolicy52** _retval) override;
  NS_IMETHOD ActivateDomainPolicyInternal(nsIDomainPolicy52** _retval) override;

  static nsScriptSecurityManager* GetScriptSecurityManager();

  // Invoked exactly once, by XPConnect.
  static void InitStatics();

  void InitJSCallbacks(JSContext* aCx);

  // This has to be static because it is called after gScriptSecMan is cleared.
  static void ClearJSCallbacks(JSContext* aCx);

  static already_AddRefed<mozilla::SystemPrincipal>
  SystemPrincipalSingletonConstructor();

  /**
   * Utility method for comparing two URIs.  For security purposes, two URIs
   * are equivalent if their schemes, hosts, and ports (if any) match.  This
   * method returns true if aSubjectURI and aObjectURI have the same origin,
   * false otherwise.
   */
  static bool SecurityCompareURIs(nsIURI* aSourceURI, nsIURI* aTargetURI);
  static bool IsHttpOrHttpsAndCrossOrigin(nsIURI* aUriA, nsIURI* aUriB);

  static nsresult ReportError(const char* aMessageTag, nsIURI* aSource,
                              nsIURI* aTarget, bool aFromPrivateWindow,
                              uint64_t aInnerWindowID = 0);
  static nsresult ReportError(const char* aMessageTag,
                              const nsACString& sourceSpec,
                              const nsACString& targetSpec,
                              bool aFromPrivateWindow,
                              uint64_t aInnerWindowID = 0);

  static bool GetStrictFileOriginPolicy() { return sStrictFileOriginPolicy; }

  void DeactivateDomainPolicy();

 private:
  // GetScriptSecurityManager is the only call that can make one
  nsScriptSecurityManager();
  virtual ~nsScriptSecurityManager();

  // Decides, based on CSP, whether or not eval() and stuff can be executed.
  MOZ_CAN_RUN_SCRIPT static bool ContentSecurityPolicyPermitsJSAction(
      JSContext* aCx, JS::RuntimeCode aKind, JS::Handle<JSString*> aCodeString,
      JS::CompilationType aCompilationType,
      JS::Handle<JS::StackGCVector<JSString*>> aParameterStrings,
      JS::Handle<JSString*> aBodyString,
      JS::Handle<JS::StackGCVector<JS::Value>> aParameterArgs,
      JS::Handle<JS::Value> aBodyArg, bool* aOutCanCompileStrings);

  static bool JSPrincipalsSubsume(JSPrincipals* first, JSPrincipals* second);

  nsresult Init();

  nsresult InitPrefs();

  static void ScriptSecurityPrefChanged(const char* aPref, void* aSelf);
  void ScriptSecurityPrefChanged(const char* aPref = nullptr);

  inline void AddSitesToFileURIAllowlist(const nsCString& aSiteList);

  nsresult GetChannelResultPrincipal(nsIChannel* aChannel,
                                     nsIPrincipal** aPrincipal,
                                     bool aIgnoreSandboxing);

  nsresult CheckLoadURIFlags(nsIURI* aSourceURI, nsIURI* aTargetURI,
                             nsIURI* aSourceBaseURI, nsIURI* aTargetBaseURI,
                             uint32_t aFlags, bool aFromPrivateWindow,
                             uint64_t aInnerWindowID);

  // Returns the file URI allowlist, initializing it if it has not been
  // initialized.
  const nsTArray<nsCOMPtr<nsIURI>>& EnsureFileURIAllowlist();

  nsCOMPtr<nsIPrincipal> mSystemPrincipal;
  bool mPrefInitialized;
  bool mIsJavaScriptEnabled;

  // List of URIs whose domains and sub-domains are allowlisted to allow
  // access to file: URIs.  Lazily initialized; isNothing() when not yet
  // initialized.
  mozilla::Maybe<nsTArray<nsCOMPtr<nsIURI>>> mFileURIAllowlist;

  // This machinery controls new-style domain policies. The old-style
  // policy machinery will be removed soon.
  nsCOMPtr<nsIDomainPolicy> mDomainPolicy;

  static std::atomic<bool> sStrictFileOriginPolicy;

  static mozilla::StaticRefPtr<nsIIOService> sIOService;
  static nsIStringBundle* sStrBundle;
};

#endif  // nsScriptSecurityManager_h_
