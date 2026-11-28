/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// Conversions between the 52 listener interfaces (with a context argument)
// and their 153 twins, and fallbacks for 153-only request/channel members on
// objects that only implement the 52 interfaces (script implementations).
// Native listeners implement both twins, so the conversions are a QI for
// them; script listeners get a wrapper that keeps the 52 context.

#ifndef mozilla_net_StreamListenerAdapters_h
#define mozilla_net_StreamListenerAdapters_h

#include "nsCOMPtr.h"
#include "nsIChannel.h"
#include "nsIProgressEventSink.h"
#include "nsIRequest.h"
#include "nsIRequestObserver.h"
#include "nsIStreamListener.h"
#include "nsStringFwd.h"

// The 153 view of a 52 listener; aContext is passed to the 52 methods when
// the listener has to be wrapped.
already_AddRefed<nsIStreamListener153> NS_StreamListener153(
    nsIStreamListener* aListener, nsISupports* aContext = nullptr);
already_AddRefed<nsIRequestObserver153> NS_RequestObserver153(
    nsIRequestObserver* aObserver, nsISupports* aContext = nullptr);

// The 52 view of a 153 listener (the context the 52 caller passes is
// ignored, as 153 listeners have none).
already_AddRefed<nsIStreamListener> NS_StreamListener52(
    nsIStreamListener153* aListener);
already_AddRefed<nsIRequestObserver> NS_RequestObserver52(
    nsIRequestObserver153* aObserver);

// The 153 view of a 52 progress sink; status codes are translated to their
// 52 values for wrapped (script) sinks.
already_AddRefed<nsIProgressEventSink153> NS_ProgressEventSink153(
    nsIProgressEventSink* aSink);

// nsIChannel153::AsyncOpen on a channel held as nsIChannel; channels that only
// implement the 52 interface get the 52 asyncOpen with a wrapped listener.
nsresult NS_AsyncOpen153(nsIChannel* aChannel, nsIStreamListener153* aListener);

// nsIRequest153::CancelWithReason, falling back to Cancel.
nsresult NS_CancelWithReason(nsIRequest* aRequest, nsresult aStatus,
                             const nsACString& aReason);

#endif  // mozilla_net_StreamListenerAdapters_h
