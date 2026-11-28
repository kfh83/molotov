/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsIJSMutableURI_h
#define nsIJSMutableURI_h

#include "mozilla/Assertions.h"
#include "mozilla/Atomics.h"
#include "nsCOMPtr.h"
#include "nsIMutable.h"
#include "nsThreadUtils.h"

#define NS_IJSMUTABLEURI_IID \
  {0x8ca975e6, 0xdde4, 0x40af, {0x88, 0x83, 0x36, 0xfc, 0xf9, 0xbb, 0x8f, 0x35}}

/**
 * The 52 nsIMutable state of a URI. A URI is mutable (its 52 setters work)
 * from the moment XPConnect hands it to script as its only reference until
 * native code first receives it; after that it is frozen for good. URIs that
 * native code creates and keeps are never mutable.
 */
class NS_NO_VTABLE nsIJSMutableURI : public nsIMutable {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IJSMUTABLEURI_IID)

  virtual bool IsJSMutable() = 0;

  // Called on the main thread by XPConnect when the URI reaches script as its
  // only reference. Returns whether the URI is mutable afterwards.
  virtual bool MarkJSMutable() = 0;

  // Called by XPConnect when native code receives the URI from script.
  virtual void FreezeForNative() = 0;
};

namespace mozilla::net {

class URIJSMutability {
 public:
  URIJSMutability() = default;
  // A copy is a new URI that script has not seen.
  URIJSMutability(const URIJSMutability&) {}
  URIJSMutability& operator=(const URIJSMutability&) { return *this; }
  ~URIJSMutability() {
    if (mState == State::JSMutable) {
      --sLiveCount;
    }
  }

  // Whether any URI is script-mutable right now; lets XPConnect skip its
  // checks in the common case.
  static bool AnyLive() { return sLiveCount != 0; }

  bool IsMutable() const { return mState == State::JSMutable; }

  nsresult EnsureMutable() const {
    if (mState != State::JSMutable) {
      return NS_ERROR_ABORT;
    }
    MOZ_ASSERT(NS_IsMainThread(), "script-mutable URI used off main thread");
    return NS_IsMainThread() ? NS_OK : NS_ERROR_ABORT;
  }

  bool MarkJSMutable() {
    MOZ_ASSERT(NS_IsMainThread());
    if (mState == State::Native) {
      mState = State::JSMutable;
      ++sLiveCount;
    }
    return mState == State::JSMutable;
  }

  void Freeze() {
    if (mState == State::JSMutable) {
      mState = State::Frozen;
      --sLiveCount;
    }
  }

  nsresult GetMutable(bool* aMutable) const {
    *aMutable = IsMutable();
    return NS_OK;
  }

  nsresult SetMutable(bool aMutable) {
    NS_ENSURE_ARG(IsMutable() || !aMutable);
    if (!aMutable) {
      Freeze();
    }
    return NS_OK;
  }

 private:
  enum class State : uint8_t { Native, JSMutable, Frozen };
  State mState = State::Native;

  static Atomic<uint32_t> sLiveCount;
};

// Freezes aNative if it is a script-mutable URI. Called where native code
// receives an object from script.
inline void FreezeJSMutableURI(nsISupports* aNative) {
  if (!aNative || !URIJSMutability::AnyLive()) {
    return;
  }
  nsCOMPtr<nsIJSMutableURI> uri = do_QueryInterface(aNative);
  if (uri) {
    uri->FreezeForNative();
  }
}

}  // namespace mozilla::net

#define NS_DECL_NSIJSMUTABLEURI(_state)                    \
  NS_IMETHOD GetMutable(bool* aMutable) override {         \
    return _state.GetMutable(aMutable);                    \
  }                                                        \
  NS_IMETHOD SetMutable(bool aMutable) override {          \
    return _state.SetMutable(aMutable);                    \
  }                                                        \
  bool IsJSMutable() override { return _state.IsMutable(); } \
  bool MarkJSMutable() override { return _state.MarkJSMutable(); } \
  void FreezeForNative() override { _state.Freeze(); }

// The nsIURI members only the 52 declaration has.
#define NS_DECL_NSIURI52_ONLY                                                 \
  NS_IMETHOD SetSpec(const nsACString& aSpec) override;                       \
  NS_IMETHOD SetScheme(const nsACString& aScheme) override;                   \
  NS_IMETHOD SetUserPass(const nsACString& aUserPass) override;               \
  NS_IMETHOD SetUsername(const nsACString& aUsername) override;               \
  NS_IMETHOD SetPassword(const nsACString& aPassword) override;               \
  NS_IMETHOD SetHostPort(const nsACString& aHostPort) override;               \
  NS_IMETHOD SetHostAndPort(const nsACString& hostport) override;             \
  NS_IMETHOD SetHost(const nsACString& aHost) override;                       \
  NS_IMETHOD SetPort(int32_t aPort) override;                                 \
  NS_IMETHOD GetPath(nsACString& aPath) override;                             \
  NS_IMETHOD SetPath(const nsACString& aPath) override;                       \
  NS_IMETHOD Clone(nsIURI** _retval) override;                                \
  NS_IMETHOD GetOriginCharset(nsACString& aOriginCharset) override;           \
  NS_IMETHOD SetRef(const nsACString& aRef) override;                         \
  NS_IMETHOD CloneIgnoringRef(nsIURI** _retval) override;                     \
  NS_IMETHOD CloneWithNewRef(const nsACString& newRef, nsIURI** _retval)      \
      override;

// The 52 nsIURIWithQuery setters; its getters are nsIURI153's.
#define NS_DECL_NSIURIWITHQUERY52_ONLY                          \
  NS_IMETHOD SetFilePath(const nsACString& aFilePath) override; \
  NS_IMETHOD SetQuery(const nsACString& aQuery) override;

// The 52 nsIURL setters; its getters are nsIURL153's.
#define NS_DECL_NSIURL52_ONLY                                           \
  NS_IMETHOD SetDirectory(const nsACString& aDirectory) override;       \
  NS_IMETHOD SetFileName(const nsACString& aFileName) override;         \
  NS_IMETHOD SetFileBaseName(const nsACString& aFileBaseName) override; \
  NS_IMETHOD SetFileExtension(const nsACString& aFileExtension) override;

/**
 * Defines the 52-only nsIURI members of _class in terms of its internal
 * setters (SetSpecInternal, SetSchemeInternal, ..., SetPathQueryRef,
 * SetRefInternal), its Clone and its JS mutability state _state.
 */
#define NS_IMPL_NSIURI52_ONLY(_class, _state)                                 \
  NS_IMETHODIMP _class::SetSpec(const nsACString& aSpec) {                    \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetSpecInternal(aSpec);                                            \
  }                                                                           \
  NS_IMETHODIMP _class::SetScheme(const nsACString& aScheme) {                \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetSchemeInternal(aScheme);                                        \
  }                                                                           \
  NS_IMETHODIMP _class::SetUserPass(const nsACString& aUserPass) {            \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetUserPassInternal(aUserPass);                                    \
  }                                                                           \
  NS_IMETHODIMP _class::SetUsername(const nsACString& aUsername) {            \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetUsernameInternal(aUsername);                                    \
  }                                                                           \
  NS_IMETHODIMP _class::SetPassword(const nsACString& aPassword) {            \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetPasswordInternal(aPassword);                                    \
  }                                                                           \
  NS_IMETHODIMP _class::SetHostPort(const nsACString& aHostPort) {            \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetHostPortInternal(aHostPort);                                    \
  }                                                                           \
  NS_IMETHODIMP _class::SetHostAndPort(const nsACString& aHostPort) {         \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    nsresult rv = SetPortInternal(-1);                                        \
    NS_ENSURE_SUCCESS(rv, rv);                                                \
    return SetHostPortInternal(aHostPort);                                    \
  }                                                                           \
  NS_IMETHODIMP _class::SetHost(const nsACString& aHost) {                    \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetHostInternal(aHost);                                            \
  }                                                                           \
  NS_IMETHODIMP _class::SetPort(int32_t aPort) {                              \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetPortInternal(aPort);                                            \
  }                                                                           \
  NS_IMETHODIMP _class::GetPath(nsACString& aPath) {                          \
    return GetPathQueryRef(aPath);                                            \
  }                                                                           \
  NS_IMETHODIMP _class::SetPath(const nsACString& aPath) {                    \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetPathQueryRef(aPath);                                            \
  }                                                                           \
  NS_IMETHODIMP _class::GetOriginCharset(nsACString& aOriginCharset) {        \
    aOriginCharset.Truncate();                                                \
    return NS_OK;                                                             \
  }                                                                           \
  NS_IMETHODIMP _class::SetRef(const nsACString& aRef) {                      \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);                \
    return SetRefInternal(aRef);                                              \
  }                                                                           \
  NS_IMETHODIMP _class::CloneIgnoringRef(nsIURI** aResult) {                  \
    return CloneWithNewRef(""_ns, aResult);                                   \
  }                                                                           \
  NS_IMETHODIMP _class::CloneWithNewRef(const nsACString& aNewRef,            \
                                        nsIURI** aResult) {                   \
    nsCOMPtr<nsIURI> clone;                                                   \
    nsresult rv = Clone(getter_AddRefs(clone));                               \
    NS_ENSURE_SUCCESS(rv, rv);                                                \
    rv = static_cast<_class*>(clone.get())->SetRefInternal(aNewRef);          \
    NS_ENSURE_SUCCESS(rv, rv);                                                \
    clone.forget(aResult);                                                    \
    return NS_OK;                                                             \
  }

#define NS_IMPL_NSIURIWITHQUERY52_ONLY(_class, _state)                \
  NS_IMETHODIMP _class::SetFilePath(const nsACString& aFilePath) {    \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);        \
    return SetFilePathInternal(aFilePath);                            \
  }                                                                   \
  NS_IMETHODIMP _class::SetQuery(const nsACString& aQuery) {          \
    NS_ENSURE_SUCCESS(_state.EnsureMutable(), NS_ERROR_ABORT);        \
    return SetQueryInternal(aQuery);                                  \
  }

#endif  // nsIJSMutableURI_h
