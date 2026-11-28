/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsAlertsUtils.h"

#include "nsCOMPtr.h"
#include "nsComponentManagerUtils.h"
#include "nsContentUtils.h"
#include "nsIURI.h"
#include "nsString.h"

/* static */
bool nsAlertsUtils::IsActionablePrincipal(nsIPrincipal* aPrincipal) {
  return aPrincipal &&
         !nsContentUtils::IsSystemOrExpandedPrincipal(aPrincipal) &&
         !aPrincipal->GetIsNullPrincipal();
}

/* static */
void nsAlertsUtils::GetSourceHostPort(nsIPrincipal* aPrincipal,
                                      nsAString& aHostPort) {
  aHostPort.Truncate();
  if (!IsActionablePrincipal(aPrincipal)) {
    return;
  }
  nsAutoCString hostPort;
  if (NS_WARN_IF(NS_FAILED(aPrincipal->GetHostPort(hostPort)))) {
    return;
  }
  CopyUTF8toUTF16(hostPort, aHostPort);
}

/* static */
nsresult nsAlertsUtils::GetOrigin(nsIPrincipal* aPrincipal,
                                  nsACString& aOrigin) {
  aOrigin.SetIsVoid(true);
  if (!IsActionablePrincipal(aPrincipal)) {
    return NS_OK;
  }
  return aPrincipal->GetOrigin(aOrigin);
}

/* static */
nsresult nsAlertsUtils::CreateAlert52(
    const nsAString& aImageUrl, const nsAString& aAlertTitle,
    const nsAString& aAlertText, bool aAlertTextClickable,
    const nsAString& aAlertCookie, const nsAString& aAlertName,
    const nsAString& aBidi, const nsAString& aLang, const nsAString& aData,
    nsIPrincipal52* aPrincipal, bool aInPrivateBrowsing,
    bool aRequireInteraction, nsIAlertNotification** aAlert) {
  nsCOMPtr<nsIAlertNotification> alert =
      do_CreateInstance(ALERT_NOTIFICATION_CONTRACTID);
  NS_ENSURE_TRUE(alert, NS_ERROR_FAILURE);
  nsresult rv = alert->Init(aAlertName, aImageUrl, aAlertTitle, aAlertText,
                            aAlertTextClickable, aAlertCookie, aBidi, aLang,
                            aData, aPrincipal, aInPrivateBrowsing,
                            aRequireInteraction);
  NS_ENSURE_SUCCESS(rv, rv);
  alert.forget(aAlert);
  return NS_OK;
}
