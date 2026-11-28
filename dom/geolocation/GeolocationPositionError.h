/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_GeolocationPositionError_h
#define mozilla_dom_GeolocationPositionError_h

#include "mozilla/dom/CallbackObject.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMGeoPositionError.h"
#include "nsISupportsImpl.h"
#include "nsWrapperCache.h"

class nsIDOMGeoPositionErrorCallback;

namespace mozilla::dom {
class PositionErrorCallback;
class Geolocation;
typedef CallbackObjectHolder<PositionErrorCallback,
                             nsIDOMGeoPositionErrorCallback>
    GeoPositionErrorCallback;

class GeolocationPositionError final : public nsIDOMGeoPositionError,
                                       public nsWrapperCache {
 public:
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_WRAPPERCACHE_CLASS(GeolocationPositionError)

  // Firefox 52's nsIDOMGeoPositionError.
  NS_IMETHOD GetCode(int16_t* aCode) override;
  NS_IMETHOD GetMessage(nsAString& aMessage) override;

  GeolocationPositionError(Geolocation* aParent, int16_t aCode);

  nsWrapperCache* GetParentObject() const;

  virtual JSObject* WrapObject(JSContext* aCx,
                               JS::Handle<JSObject*> aGivenProto) override;

  int16_t Code() const { return mCode; }

  void GetMessage153(nsAString& aMessage) const;

  MOZ_CAN_RUN_SCRIPT
  void NotifyCallback(const GeoPositionErrorCallback& callback);

 private:
  ~GeolocationPositionError();
  int16_t mCode;
  RefPtr<Geolocation> mParent;
};

}  // namespace mozilla::dom

#endif /* mozilla_dom_GeolocationPositionError_h */
