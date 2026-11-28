/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsAlertsUtils_h
#define nsAlertsUtils_h

#include "nsCOMPtr.h"
#include "nsIAlertsService.h"
#include "nsIPrincipal.h"
#include "nsString.h"

class nsAlertsUtils final {
 public:
  nsAlertsUtils() = delete;
  /**
   * Indicates whether an alert from |aPrincipal| should include the source
   * string and action buttons. Returns false if |aPrincipal| is |nullptr|, or
   * a system, expanded, or null principal.
   */
  static bool IsActionablePrincipal(nsIPrincipal* aPrincipal);

  /**
   * Sets |aHostPort| to the host and port from |aPrincipal|'s URI, or an
   * empty string if |aPrincipal| is not actionable.
   */
  static void GetSourceHostPort(nsIPrincipal* aPrincipal, nsAString& aHostPort);

  /**
   * Sets |aOrigin| to the origin from |aPrincipal|, or an error if |aPrincipal|
   * is not actionable.
   */
  static nsresult GetOrigin(nsIPrincipal* aPrincipal, nsACString& aOrigin);

  /**
   * Creates an alert initialized with the 52 nsIAlertNotification.init
   * arguments, as nsIAlertsService.showAlertNotification passes them.
   */
  static nsresult CreateAlert52(
      const nsAString& aImageUrl, const nsAString& aAlertTitle,
      const nsAString& aAlertText, bool aAlertTextClickable,
      const nsAString& aAlertCookie, const nsAString& aAlertName,
      const nsAString& aBidi, const nsAString& aLang, const nsAString& aData,
      nsIPrincipal52* aPrincipal, bool aInPrivateBrowsing,
      bool aRequireInteraction, nsIAlertNotification** aAlert);
};

// The 52 nsIAlertsService members of a class implementing both twins; ShowAlert
// has one signature in both and serves both vtables.
#define NS_DECL_NSIALERTSSERVICE52_ADAPTERS                                    \
  NS_IMETHOD ShowPersistentNotification(const nsAString& aPersistentData,     \
                                        nsIAlertNotification* aAlert,         \
                                        nsIObserver* aAlertListener) override; \
  NS_IMETHOD ShowAlertNotification(                                           \
      const nsAString& aImageUrl, const nsAString& aAlertTitle,               \
      const nsAString& aAlertText, bool aAlertTextClickable,                  \
      const nsAString& aAlertCookie, nsIObserver* aAlertListener,             \
      const nsAString& aAlertName, const nsAString& aBidi,                    \
      const nsAString& aLang, const nsAString& aData,                         \
      nsIPrincipal52* aPrincipal, bool aInPrivateBrowsing,                    \
      bool aRequireInteraction) override;                                     \
  NS_IMETHOD CloseAlert(const nsAString& aAlertName,                          \
                        nsIPrincipal52* aPrincipal) override;

#define NS_IMPL_NSIALERTSSERVICE52_ADAPTERS(_class)                           \
  NS_IMETHODIMP _class::ShowPersistentNotification(                           \
      const nsAString& aPersistentData, nsIAlertNotification* aAlert,         \
      nsIObserver* aAlertListener) {                                          \
    return ShowAlert(aAlert, aAlertListener);                                 \
  }                                                                           \
  NS_IMETHODIMP _class::ShowAlertNotification(                                \
      const nsAString& aImageUrl, const nsAString& aAlertTitle,               \
      const nsAString& aAlertText, bool aAlertTextClickable,                  \
      const nsAString& aAlertCookie, nsIObserver* aAlertListener,             \
      const nsAString& aAlertName, const nsAString& aBidi,                    \
      const nsAString& aLang, const nsAString& aData,                         \
      nsIPrincipal52* aPrincipal, bool aInPrivateBrowsing,                    \
      bool aRequireInteraction) {                                             \
    nsCOMPtr<nsIAlertNotification> alert;                                     \
    nsresult rv = nsAlertsUtils::CreateAlert52(                               \
        aImageUrl, aAlertTitle, aAlertText, aAlertTextClickable,              \
        aAlertCookie, aAlertName, aBidi, aLang, aData, aPrincipal,            \
        aInPrivateBrowsing, aRequireInteraction, getter_AddRefs(alert));      \
    NS_ENSURE_SUCCESS(rv, rv);                                                \
    return ShowAlert(alert, aAlertListener);                                  \
  }                                                                           \
  NS_IMETHODIMP _class::CloseAlert(const nsAString& aAlertName,               \
                                   nsIPrincipal52* aPrincipal) {              \
    return CloseAlert(aAlertName, false);                                     \
  }

#endif /* nsAlertsUtils_h */
