/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsWindowMediator_h_
#define nsWindowMediator_h_

#include "nsCOMPtr.h"
#include "nsIWindowMediator.h"
#include "nsIObserver.h"
#include "nsTArray.h"
#include "nsPIDOMWindow.h"
#include "nsString.h"
#include "nsWeakReference.h"
#include "nsTObserverArray.h"

class nsAppShellWindowEnumerator;
class nsASAppWindowEarlyToLateEnumerator;
class nsASDOMWindowEarlyToLateEnumerator;
class nsASDOMWindowFrontToBackEnumerator;
class nsASDOMWindowBackToFrontEnumerator;
class nsASAppWindowFrontToBackEnumerator;
class nsASAppWindowBackToFrontEnumerator;
class nsIWindowMediatorListener;
class nsIWindowMediatorListener52;
class nsIXULWindow;
struct nsWindowInfo;

class nsWindowMediator : public nsIWindowMediator,
                         public nsIWindowMediator_44,
                         public nsIObserver,
                         public nsSupportsWeakReference {
  friend class nsAppShellWindowEnumerator;
  friend class nsASAppWindowEarlyToLateEnumerator;
  friend class nsASDOMWindowEarlyToLateEnumerator;
  friend class nsASDOMWindowFrontToBackEnumerator;
  friend class nsASDOMWindowBackToFrontEnumerator;
  friend class nsASAppWindowFrontToBackEnumerator;
  friend class nsASAppWindowBackToFrontEnumerator;

 protected:
  virtual ~nsWindowMediator();

 public:
  nsWindowMediator();

  nsresult Init();

  NS_DECL_ISUPPORTS
  NS_DECL_NSIWINDOWMEDIATOR
  NS_DECL_NSIOBSERVER

  // nsIWindowMediator52 members that differ from the 153 ones.
  NS_IMETHOD GetXULWindowEnumerator(const char16_t* aWindowType,
                                    nsISimpleEnumerator** aResult) override;
  NS_IMETHOD GetZOrderDOMWindowEnumerator(const char16_t* aWindowType,
                                          bool aFrontToBack,
                                          nsISimpleEnumerator** aResult) override;
  NS_IMETHOD GetZOrderXULWindowEnumerator(const char16_t* aWindowType,
                                          bool aFrontToBack,
                                          nsISimpleEnumerator** aResult) override;
  NS_IMETHOD RegisterWindow(nsIXULWindow* aWindow) override;
  NS_IMETHOD UnregisterWindow(nsIXULWindow* aWindow) override;
  NS_IMETHOD UpdateWindowTimeStamp(nsIXULWindow* aWindow) override;
  NS_IMETHOD UpdateWindowTitle(nsIXULWindow* aWindow,
                               const char16_t* aTitle) override;
  NS_IMETHOD CalculateZPosition(nsIXULWindow* aWindow, uint32_t aPosition,
                                nsIWidget* aBelow, uint32_t* aOutPosition,
                                nsIWidget** aOutBelow,
                                bool* aAltered) override;
  NS_IMETHOD SetZPosition(nsIXULWindow* aWindow, uint32_t aPosition,
                          nsIXULWindow* aBelow) override;
  NS_IMETHOD GetZLevel(nsIXULWindow* aWindow, uint32_t* aZLevel) override;
  NS_IMETHOD SetZLevel(nsIXULWindow* aWindow, uint32_t aZLevel) override;
  NS_IMETHOD AddListener(nsIWindowMediatorListener52* aListener) override;
  NS_IMETHOD RemoveListener(nsIWindowMediatorListener52* aListener) override;

  static nsresult GetDOMWindow(nsIAppWindow* inWindow,
                               nsCOMPtr<nsPIDOMWindowOuter>& outDOMWindow);

 private:
  void AddEnumerator(nsAppShellWindowEnumerator* inEnumerator);
  int32_t RemoveEnumerator(nsAppShellWindowEnumerator* inEnumerator);

  nsWindowInfo* MostRecentWindowInfo(const char16_t* inType,
                                     WindowMediatorFilter aFilter);

  nsresult UnregisterWindow(nsWindowInfo* inInfo);
  nsWindowInfo* GetInfoFor(nsIAppWindow* aWindow);
  nsWindowInfo* GetInfoFor(nsIWidget* aWindow);

  nsTArray<nsAppShellWindowEnumerator*> mEnumeratorList;
  nsWindowInfo* mOldestWindow;
  nsWindowInfo* mTopmostWindow;
  int32_t mTimeStamp;
  bool mReady;

  // A listener added through either twin; open and close go to the 153
  // listener when it has one, title changes to the 52 one.
  struct ListenerEntry {
    nsCOMPtr<nsIWindowMediatorListener> m153;
    nsCOMPtr<nsIWindowMediatorListener52> m52;
  };
  void RemoveListenerEntry(nsISupports* aListener);

  nsTObserverArray<ListenerEntry> mListeners;
};

#endif
