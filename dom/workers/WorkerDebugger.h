/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_workers_WorkerDebugger_h
#define mozilla_dom_workers_WorkerDebugger_h

#include "mozilla/dom/WorkerScope.h"
#include "nsCOMPtr.h"
#include "nsIWorkerDebugger.h"
#include "nsProxyRelease.h"

class mozIDOMWindow;
class nsIPrincipal;
class nsPIDOMWindowInner;

namespace mozilla::dom {

class WorkerPrivate;

class WorkerDebugger : public nsIWorkerDebugger, public nsIWorkerDebugger153 {
  class ReportDebuggerErrorRunnable;
  class PostDebuggerMessageRunnable;

  CheckedUnsafePtr<WorkerPrivate> mWorkerPrivate;
  bool mIsInitialized;
  nsTArray<nsCOMPtr<nsIWorkerDebuggerListener>> mListeners;
  nsTArray<nsCOMPtr<nsIWorkerDebuggerListener153>> mListeners153;
  nsMainThreadPtrHandle<WorkerDebugger> mSelfHandle;

 public:
  static already_AddRefed<WorkerDebugger> Create(WorkerPrivate* aWorkerPrivate);

  NS_DECL_ISUPPORTS
  // Firefox 52's nsIWorkerDebugger shares every member with
  // nsIWorkerDebugger153 except its listener and principal types.
  NS_DECL_NSIWORKERDEBUGGER153
  NS_IMETHOD AddListener(nsIWorkerDebuggerListener* aListener) override;
  NS_IMETHOD RemoveListener(nsIWorkerDebuggerListener* aListener) override;
  NS_IMETHOD GetPrincipal(nsIPrincipal52** aResult) override;

  void AssertIsOnParentThread();

  void Close();

  void PostMessageToDebugger(const nsAString& aMessage);

  void ReportErrorToDebugger(const nsACString& aFilename, uint32_t aLineno,
                             const nsAString& aMessage);

 private:
  explicit WorkerDebugger(WorkerPrivate* aWorkerPrivate);
  virtual ~WorkerDebugger();

  void PostMessageToDebuggerOnMainThread(const nsAString& aMessage);

  void ReportErrorToDebuggerOnMainThread(const nsACString& aFilename,
                                         uint32_t aLineno,
                                         const nsAString& aMessage);

  nsCOMPtr<nsPIDOMWindowInner> DedicatedWorkerWindow();
};

// WorkerDebugger implements both nsIWorkerDebugger twins; its identity is the
// 52 one (NS_IMPL_ISUPPORTS_CI lists it first).
inline nsISupports* ToSupports(WorkerDebugger* aDebugger) {
  return static_cast<nsIWorkerDebugger*>(aDebugger);
}

}  // namespace mozilla::dom

#endif  // mozilla_dom_workers_WorkerDebugger_h
