/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef DefaultURI_h_
#define DefaultURI_h_

#include "nsIIPCSerializableURI.h"
#include "nsIJSMutableURI.h"
#include "nsIURI.h"
#include "nsIURIWithSizeOf.h"
#include "nsISerializable.h"
#include "nsIURIMutator.h"
#include "mozilla/net/MozURL.h"

namespace mozilla {
namespace net {

class DefaultURI : public nsIURI,
                   public nsIURI153,
                   public nsIJSMutableURI,
                   public nsISerializable,
                   public nsIIPCSerializableURI,
                   public nsIURIWithSizeOf {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIURI153
  NS_DECL_NSIURI52_ONLY
  NS_DECL_NSIJSMUTABLEURI(mJSMutability)
  NS_DECL_NSISERIALIZABLE
  NS_DECL_NSIIPCSERIALIZABLEURI
  NS_DECL_NSIURIWITHSIZEOF

  using nsIURI153::GetSpecOrDefault;

  class Mutator final : public nsIURIMutator, public nsISerializable {
    NS_DECL_ISUPPORTS
    NS_DECL_NSIURISETSPEC
    NS_DECL_NSIURISETTERS
    NS_DECL_NSIURIMUTATOR

    NS_IMETHOD
    Write(nsIObjectOutputStream* aOutputStream) override {
      MOZ_ASSERT_UNREACHABLE("nsIURIMutator.write() should never be called");
      return NS_ERROR_NOT_IMPLEMENTED;
    }

    [[nodiscard]] NS_IMETHOD Read(nsIObjectInputStream* aStream) override;

    explicit Mutator() = default;

   private:
    virtual ~Mutator() = default;
    void Init(DefaultURI* aFrom) { mMutator = Some(aFrom->mURL->Mutate()); }

    Maybe<MozURL::Mutator> mMutator;

    friend class DefaultURI;
  };

 private:
  virtual ~DefaultURI() = default;

  // Replaces mURL with the result of applying aSetters to a mutator of it.
  template <typename F>
  nsresult ReplaceURL(F&& aSetters);
  nsresult SetSpecInternal(const nsACString& aSpec);
  nsresult SetSchemeInternal(const nsACString& aScheme);
  nsresult SetUserPassInternal(const nsACString& aUserPass);
  nsresult SetUsernameInternal(const nsACString& aUsername);
  nsresult SetPasswordInternal(const nsACString& aPassword);
  nsresult SetHostPortInternal(const nsACString& aHostPort);
  nsresult SetHostInternal(const nsACString& aHost);
  nsresult SetPortInternal(int32_t aPort);
  nsresult SetPathQueryRef(const nsACString& aPathQueryRef);
  nsresult SetRefInternal(const nsACString& aRef);

  RefPtr<MozURL> mURL;
  URIJSMutability mJSMutability;
};

}  // namespace net
}  // namespace mozilla

#endif  // DefaultURI_h_
