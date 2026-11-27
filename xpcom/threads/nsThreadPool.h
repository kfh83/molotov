/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsThreadPool_h_
#define nsThreadPool_h_

#include "nsITargetShutdownTask.h"
#include "nsIThread.h"
#include "nsIThreadPool.h"
#include "nsIRunnable.h"
#include "nsCOMArray.h"
#include "nsCOMPtr.h"
#include "nsThreadUtils.h"
#include "mozilla/Atomics.h"
#include "mozilla/AlreadyAddRefed.h"
#include "mozilla/CondVar.h"
#include "mozilla/EventQueue.h"
#include "mozilla/LinkedList.h"
#include "mozilla/Mutex.h"
#include "mozilla/TargetShutdownTaskSet.h"

class nsIThread153;

class nsThreadPool final : public mozilla::Runnable, public nsIThreadPool153 {
 public:
  NS_DECL_ISUPPORTS_INHERITED
  NS_DECL_NSIEVENTTARGET_FULL
  NS_DECL_NSITHREADPOOL153
  NS_DECL_NSIRUNNABLE

  // nsIThreadPool's idleThreadTimeout, mapped to idleThreadMaximumTimeout and
  // served to the 52 interface through ThreadPool52.
  nsresult GetIdleThreadTimeout(uint32_t* aIdleThreadTimeout);
  nsresult SetIdleThreadTimeout(uint32_t aIdleThreadTimeout);

  nsThreadPool();

  static void InitTLS();
  static nsThreadPool* GetCurrentThreadPool();

 private:
  ~nsThreadPool();

  struct MRUIdleEntry;  // forward declaration only, see nsThreadPool.cpp

  void ShutdownThread(nsIThread153* aThread);
  nsresult PutEvent(already_AddRefed<nsIRunnable> aEvent, DispatchFlags aFlags,
                    mozilla::MutexAutoLock& aProofOfLock) MOZ_REQUIRES(mMutex);
  void NotifyChangeToAllIdleThreads() MOZ_REQUIRES(mMutex);

#ifdef DEBUG
  void DebugLogPoolStatus(mozilla::MutexAutoLock& aProofOfLock,
                          MRUIdleEntry* aWakingEntry = nullptr)
      MOZ_REQUIRES(mMutex);
#endif

  mozilla::Mutex mMutex;
  nsCOMArray<nsIThread153> mThreads MOZ_GUARDED_BY(mMutex);
  mozilla::EventQueue mEvents MOZ_GUARDED_BY(mMutex);
  uint32_t mThreadLimit MOZ_GUARDED_BY(mMutex);
  uint32_t mIdleThreadLimit MOZ_GUARDED_BY(mMutex);
  mozilla::TimeDuration mIdleThreadGraceTimeout MOZ_GUARDED_BY(mMutex);
  mozilla::TimeDuration mIdleThreadMaxTimeout MOZ_GUARDED_BY(mMutex);
  mozilla::LinkedList<MRUIdleEntry> mMRUIdleThreads MOZ_GUARDED_BY(mMutex);
  nsIThread153::QoSPriority mQoSPriority MOZ_GUARDED_BY(mMutex);
  uint32_t mStackSize MOZ_GUARDED_BY(mMutex);
  nsCOMPtr<nsIThreadPoolListener> mListener MOZ_GUARDED_BY(mMutex);
  bool mShutdown MOZ_GUARDED_BY(mMutex);
  TargetShutdownTaskSet mShutdownTasks MOZ_GUARDED_BY(mMutex);
  mozilla::Atomic<bool, mozilla::Relaxed> mIsAPoolThreadFree;
  // set once before we start threads
  nsCString mName MOZ_GUARDED_BY(mMutex);
  nsThreadPoolNaming mThreadNaming;  // all data inside this is atomic
};

// The 52 nsIThreadPool of a thread pool implementing nsIThreadPool153 (Pool
// also provides the 52-only members). A tear-off, since inheriting it next to
// nsIThreadPool153 would give the pool two nsIEventTarget bases.
template <class Pool>
class ThreadPool52 final : public nsIThreadPool {
 public:
  explicit ThreadPool52(Pool* aPool) : mPool(aPool) {}

  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(ThreadPool52, override)

  NS_IMETHOD QueryInterface(REFNSIID aIID, void** aInstancePtr) override {
    if (aIID.Equals(NS_GET_IID(nsIThreadPool))) {
      *aInstancePtr = do_AddRef(static_cast<nsIThreadPool*>(this)).take();
      return NS_OK;
    }
    // Everything else, including nsISupports and the 52 nsIEventTarget, is
    // answered by the pool itself.
    return mPool->QueryInterface(aIID, aInstancePtr);
  }

  // nsIEventTarget
  NS_IMETHOD IsOnCurrentThread(bool* aResult) override {
    return mPool->IsOnCurrentThread(aResult);
  }
  NS_IMETHOD Dispatch(already_AddRefed<nsIRunnable> aEvent,
                      uint32_t aFlags) override {
    return mPool->Dispatch(std::move(aEvent), aFlags);
  }
  NS_IMETHOD DispatchFromScript(nsIRunnable* aEvent, uint32_t aFlags) override {
    return mPool->DispatchFromScript(aEvent, aFlags);
  }
  NS_IMETHOD DelayedDispatch(already_AddRefed<nsIRunnable> aEvent,
                             uint32_t aDelay) override {
    return mPool->DelayedDispatch(std::move(aEvent), aDelay);
  }

  // nsIThreadPool
  NS_IMETHOD Shutdown() override { return mPool->Shutdown(); }
  NS_IMETHOD GetThreadLimit(uint32_t* aValue) override {
    return mPool->GetThreadLimit(aValue);
  }
  NS_IMETHOD SetThreadLimit(uint32_t aValue) override {
    return mPool->SetThreadLimit(aValue);
  }
  NS_IMETHOD GetIdleThreadLimit(uint32_t* aValue) override {
    return mPool->GetIdleThreadLimit(aValue);
  }
  NS_IMETHOD SetIdleThreadLimit(uint32_t aValue) override {
    return mPool->SetIdleThreadLimit(aValue);
  }
  NS_IMETHOD GetIdleThreadTimeout(uint32_t* aValue) override {
    return mPool->GetIdleThreadTimeout(aValue);
  }
  NS_IMETHOD SetIdleThreadTimeout(uint32_t aValue) override {
    return mPool->SetIdleThreadTimeout(aValue);
  }
  NS_IMETHOD GetThreadStackSize(uint32_t* aValue) override {
    return mPool->GetThreadStackSize(aValue);
  }
  NS_IMETHOD SetThreadStackSize(uint32_t aValue) override {
    return mPool->SetThreadStackSize(aValue);
  }
  NS_IMETHOD GetListener(nsIThreadPoolListener** aListener) override {
    return mPool->GetListener(aListener);
  }
  NS_IMETHOD SetListener(nsIThreadPoolListener* aListener) override {
    return mPool->SetListener(aListener);
  }
  NS_IMETHOD SetName(const nsACString& aName) override {
    return mPool->SetName(aName);
  }

 private:
  ~ThreadPool52() = default;

  const RefPtr<Pool> mPool;
};

#define NS_THREADPOOL_CID                     \
  {/* 547ec2a8-315e-4ec4-888e-6e4264fe90eb */ \
   0x547ec2a8,                                \
   0x315e,                                    \
   0x4ec4,                                    \
   {0x88, 0x8e, 0x6e, 0x42, 0x64, 0xfe, 0x90, 0xeb}}

#endif  // nsThreadPool_h_
