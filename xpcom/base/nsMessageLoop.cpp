/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsMessageLoop.h"
#include "nsCOMPtr.h"
#include "nsIRunnable.h"
#include "nsThreadUtils.h"

NS_IMPL_ISUPPORTS(nsMessageLoop, nsIMessageLoop)

NS_IMETHODIMP
nsMessageLoop::PostIdleTask(nsIRunnable* aTask, uint32_t aEnsureRunsAfterMS) {
  NS_ENSURE_ARG_POINTER(aTask);
  nsCOMPtr<nsIRunnable> task = aTask;
  return NS_DispatchToCurrentThreadQueue(task.forget(), aEnsureRunsAfterMS,
                                         mozilla::EventQueuePriority::Idle);
}
