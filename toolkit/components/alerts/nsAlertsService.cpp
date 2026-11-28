/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "imgIContainer.h"
#include "imgIRequest.h"
#include "nsICancelable.h"
#include "nsIObserverService.h"
#include "xpcpublic.h"
#include "mozilla/AppShutdown.h"
#include "mozilla/ClearOnShutdown.h"
#include "mozilla/Services.h"
#include "mozilla/StaticPrefs_alerts.h"
#include "nsServiceManagerUtils.h"
#include "nsXULAlerts.h"

#include "nsAlertsService.h"

#include "nsToolkitCompsCID.h"
#include "nsComponentManagerUtils.h"

#ifdef MOZ_PLACES
#  include "nsIFaviconService.h"
#endif  // MOZ_PLACES

#ifdef XP_WIN
#  include <windows.h>
#  include <shellapi.h>
#endif

using namespace mozilla;

namespace {

// 52 backends loaded the image named by the alert's imageURL themselves; the
// later ones only show an image container set on the alert. Loads it first.
class AlertImageShowListener final : public nsIAlertNotificationImageListener {
 public:
  NS_DECL_ISUPPORTS

  AlertImageShowListener(nsAlertsService* aService,
                         nsIAlertNotification* aAlert,
                         nsIObserver* aAlertListener)
      : mService(aService), mAlert(aAlert), mAlertListener(aAlertListener) {}

  NS_IMETHOD OnImageReady(nsISupports* aUserData,
                          imgIRequest52* aRequest) override {
    nsCOMPtr<imgIRequest> request = do_QueryInterface(aRequest);
    nsCOMPtr<nsIAlertNotification153> alert = do_QueryInterface(mAlert);
    nsCOMPtr<imgIContainer> image;
    if (request && alert &&
        NS_SUCCEEDED(request->GetImage(getter_AddRefs(image))) && image) {
      alert->SetImage(image);
    }
    return mService->ShowAlertNow(mAlert, mAlertListener);
  }

  NS_IMETHOD OnImageMissing(nsISupports* aUserData) override {
    return mService->ShowAlertNow(mAlert, mAlertListener);
  }

 private:
  ~AlertImageShowListener() = default;

  RefPtr<nsAlertsService> mService;
  nsCOMPtr<nsIAlertNotification> mAlert;
  nsCOMPtr<nsIObserver> mAlertListener;
};

NS_IMPL_ISUPPORTS(AlertImageShowListener, nsIAlertNotificationImageListener)

// How long an alert waits for its image, as the 52 OS X backend did.
const uint32_t kAlertImageTimeoutMs = 10000;

}  // anonymous namespace

NS_IMPL_ISUPPORTS(nsAlertsService, nsIAlertsService, nsIAlertsService153,
                  nsIAlertsDoNotDisturb, nsIAlertsDoNotDisturb153, nsIObserver)

NS_IMPL_NSIALERTSSERVICE52_ADAPTERS(nsAlertsService)

nsAlertsService::nsAlertsService() : mBackend(nullptr) {
  mBackend = do_GetService(NS_SYSTEMALERTSERVICE_CONTRACTID);
}

nsresult nsAlertsService::Init() {
  if (nsCOMPtr<nsIObserverService> obsServ =
          mozilla::services::GetObserverService()) {
    (void)NS_WARN_IF(
        NS_FAILED(obsServ->AddObserver(this, "last-pb-context-exited", false)));
  }

  // The shutdown callback holds a strong reference and thus makes sure this
  // runs at shutdown.
  //
  // Note that the purpose of this shutdown cleanup is to make the leak checker
  // happy, and an early exit(0) without calling it should not break anything.
  // (See also bug 1606879)
  RunOnShutdown([self = RefPtr{this}]() { self->Teardown(); });

  return NS_OK;
}

nsAlertsService::~nsAlertsService() = default;

bool nsAlertsService::ShouldShowAlert() {
  bool result = true;

#ifdef XP_WIN
  if (!xpc::IsInAutomation()) {
    QUERY_USER_NOTIFICATION_STATE qstate;
    if (SUCCEEDED(SHQueryUserNotificationState(&qstate))) {
      if (qstate != QUNS_ACCEPTS_NOTIFICATIONS) {
        result = false;
      }
    }
  }
#endif

  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(GetDNDBackend());
  if (alertsDND) {
    bool suppressForScreenSharing = false;
    nsresult rv =
        alertsDND->GetSuppressForScreenSharing(&suppressForScreenSharing);
    if (NS_SUCCEEDED(rv)) {
      result &= !suppressForScreenSharing;
    }
  }

  return result;
}

NS_IMETHODIMP nsAlertsService::ShowAlert(nsIAlertNotification* aAlert,
                                         nsIObserver* aAlertListener) {
  NS_ENSURE_ARG(aAlert);

  nsCOMPtr<nsIAlertNotification153> alert = do_QueryInterface(aAlert);
  nsCOMPtr<imgIContainer> image;
  nsAutoString imageURL;
  if (alert && NS_SUCCEEDED(alert->GetImage(getter_AddRefs(image))) &&
      !image && NS_SUCCEEDED(aAlert->GetImageURL(imageURL)) &&
      !imageURL.IsEmpty() &&
      !AppShutdown::IsInOrBeyond(ShutdownPhase::AppShutdownConfirmed)) {
    RefPtr<AlertImageShowListener> listener =
        new AlertImageShowListener(this, aAlert, aAlertListener);
    nsCOMPtr<nsICancelable> request;
    return aAlert->LoadImage(kAlertImageTimeoutMs, listener, nullptr,
                             getter_AddRefs(request));
  }
  return ShowAlertNow(aAlert, aAlertListener);
}

nsresult nsAlertsService::ShowAlertNow(nsIAlertNotification* aAlert,
                                       nsIObserver* aAlertListener) {
  nsAutoString cookie;
  nsresult rv = aAlert->GetCookie(cookie);
  NS_ENSURE_SUCCESS(rv, rv);

  if (AppShutdown::IsInOrBeyond(ShutdownPhase::AppShutdownConfirmed)) {
    // Bailing out without calling alertfinished, because we do not want to
    // propagate an error to observers during shutdown.
    return NS_OK;
  }

  // Check if there is an optional service that handles system-level
  // notifications
  if (StaticPrefs::alerts_useSystemBackend()) {
    if (!mBackend) {
      return NS_ERROR_NOT_AVAILABLE;
    }
    return mBackend->ShowAlert(aAlert, aAlertListener);
  }

  if (!ShouldShowAlert()) {
    // Do not display the alert. Instead call alertfinished and get out.
    if (aAlertListener) {
      aAlertListener->Observe(nullptr, "alertfinished", cookie.get());
    }
    return NS_OK;
  }

  // Use XUL notifications as a fallback if above methods have failed.
  nsCOMPtr<nsIAlertsService153> xulBackend(nsXULAlerts::GetInstance());
  NS_ENSURE_TRUE(xulBackend, NS_ERROR_FAILURE);
  return xulBackend->ShowAlert(aAlert, aAlertListener);
}

NS_IMETHODIMP nsAlertsService::CloseAlert(const nsAString& aAlertName,
                                          bool aContextClosed) {
  if (!StaticPrefs::alerts_useSystemBackend()) {
    nsCOMPtr<nsIAlertsService153> xulBackend(nsXULAlerts::GetInstance());
    NS_ENSURE_TRUE(xulBackend, NS_ERROR_FAILURE);
    return xulBackend->CloseAlert(aAlertName, aContextClosed);
  }
  if (!mBackend) {
    return NS_ERROR_NOT_AVAILABLE;
  }

  return mBackend->CloseAlert(aAlertName, aContextClosed);
}

NS_IMETHODIMP nsAlertsService::GetHistory(nsTArray<nsString>& aResult) {
  if (!mBackend) {
    return NS_OK;
  }

  return mBackend->GetHistory(aResult);
}

// nsIAlertsDoNotDisturb
NS_IMETHODIMP nsAlertsService::GetManualDoNotDisturb(bool* aRetVal) {
#ifdef MOZ_WIDGET_ANDROID
  return NS_ERROR_NOT_IMPLEMENTED;
#else
  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(GetDNDBackend());
  NS_ENSURE_TRUE(alertsDND, NS_ERROR_NOT_IMPLEMENTED);
  return alertsDND->GetManualDoNotDisturb(aRetVal);
#endif
}

NS_IMETHODIMP nsAlertsService::SetManualDoNotDisturb(bool aDoNotDisturb) {
#ifdef MOZ_WIDGET_ANDROID
  return NS_ERROR_NOT_IMPLEMENTED;
#else
  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(GetDNDBackend());
  NS_ENSURE_TRUE(alertsDND, NS_ERROR_NOT_IMPLEMENTED);

  return alertsDND->SetManualDoNotDisturb(aDoNotDisturb);
#endif
}

NS_IMETHODIMP nsAlertsService::GetSuppressForScreenSharing(bool* aRetVal) {
#ifdef MOZ_WIDGET_ANDROID
  return NS_ERROR_NOT_IMPLEMENTED;
#else
  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(GetDNDBackend());
  NS_ENSURE_TRUE(alertsDND, NS_ERROR_NOT_IMPLEMENTED);
  return alertsDND->GetSuppressForScreenSharing(aRetVal);
#endif
}

NS_IMETHODIMP nsAlertsService::SetSuppressForScreenSharing(bool aSuppress) {
#ifdef MOZ_WIDGET_ANDROID
  return NS_ERROR_NOT_IMPLEMENTED;
#else
  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(GetDNDBackend());
  NS_ENSURE_TRUE(alertsDND, NS_ERROR_NOT_IMPLEMENTED);
  return alertsDND->SetSuppressForScreenSharing(aSuppress);
#endif
}

already_AddRefed<nsIAlertsDoNotDisturb153> nsAlertsService::GetDNDBackend() {
  nsCOMPtr<nsIAlertsService153> backend;
  // Try the system notification service.
  if (StaticPrefs::alerts_useSystemBackend()) {
    backend = mBackend;
  }
  if (!backend) {
    backend = nsXULAlerts::GetInstance();
  }

  nsCOMPtr<nsIAlertsDoNotDisturb153> alertsDND(do_QueryInterface(backend));
  return alertsDND.forget();
}

NS_IMETHODIMP nsAlertsService::Observe(nsISupports* aSubject,
                                       const char* aTopic,
                                       const char16_t* aData) {
  nsDependentCString topic(aTopic);
  if (topic == "last-pb-context-exited"_ns) {
    return PbmTeardown();
  }
  return NS_OK;
}

NS_IMETHODIMP nsAlertsService::Teardown() {
  nsCOMPtr<nsIAlertsService153> backend;
  // Try the system notification service.
  if (StaticPrefs::alerts_useSystemBackend()) {
    backend = mBackend;
  }
  if (!backend) {
    // We do not try nsXULAlerts here as it already uses ClearOnShutdown.
    return NS_OK;
  }
  return backend->Teardown();
}

NS_IMETHODIMP nsAlertsService::PbmTeardown() {
  nsCOMPtr<nsIAlertsService153> backend;
  // Try the system notification service.
  if (StaticPrefs::alerts_useSystemBackend()) {
    backend = mBackend;
  }
  if (!backend) {
    backend = nsXULAlerts::GetInstance();
  }
  return backend->PbmTeardown();
}

NS_IMETHODIMP nsAlertsService::IsFullscreen(bool* aRetVal) {
  *aRetVal = false;
  if (mBackend) {
    return mBackend->IsFullscreen(aRetVal);
  }
  return NS_OK;
}
