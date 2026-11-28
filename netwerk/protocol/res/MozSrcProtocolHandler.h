/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef MozSrcProtocolHandler_h_
#define MozSrcProtocolHandler_h_

#include "nsIProtocolHandler.h"
#include "nsISubstitutingProtocolHandler.h"
#include "mozilla/StaticMutex.h"
#include "SubstitutingProtocolHandler.h"

namespace mozilla {
namespace net {

class MozSrcProtocolHandler final : public nsISubstitutingProtocolHandler,
                                    public nsISubstitutingProtocolHandler153,
                                    public SubstitutingProtocolHandler,
                                    public nsSupportsWeakReference {
 public:
  NS_DECL_ISUPPORTS_INHERITED
  NS_FORWARD_NSIPROTOCOLHANDLER153(SubstitutingProtocolHandler::)
  NS_DECL_NSIPROTOCOLHANDLER_52ADAPTERS
  NS_FORWARD_NSISUBSTITUTINGPROTOCOLHANDLER153(SubstitutingProtocolHandler::)

  static already_AddRefed<MozSrcProtocolHandler> GetSingleton();

  MozSrcProtocolHandler();

 protected:
  ~MozSrcProtocolHandler() = default;

  [[nodiscard]] virtual bool ResolveSpecialCases(const nsACString& aHost,
                                                 const nsACString& aPath,
                                                 const nsACString& aPathname,
                                                 nsACString& aResult) override;

  [[nodiscard]] nsresult GetSubstitutionInternal(const nsACString& aRoot,
                                                 nsIURI** aResult) override;

 private:
  static mozilla::StaticMutex sMutex;
  static mozilla::StaticRefPtr<MozSrcProtocolHandler> sSingleton
      MOZ_GUARDED_BY(sMutex);
  nsresult Init();

  nsCString mGREURI;
};

}  // namespace net
}  // namespace mozilla

#endif /* MozSrcProtocolHandler_h_ */
