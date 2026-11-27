// The threading interfaces are declared as in Firefox 52: nsIEventTarget,
// nsIThread, nsIThreadInternal, nsIThreadManager, nsIThreadPool,
// nsIThreadPoolListener and nsITimer. The later declarations live on the
// *153 twins, which the same objects implement.

add_task(function test_iids() {
  const iids = {
    nsIEventTarget: "{88145945-3278-424e-9f37-d874cbdd9f6f}",
    nsIThread: "{5801d193-29d1-4964-a6b7-70eb697ddf2b}",
    nsIThreadInternal: "{a3a72e5f-71d9-4add-8f30-59a78fb6d5eb}",
    nsIThreadManager: "{1be89eca-e2f7-453b-8d38-c11ba247f6f3}",
    nsIThreadPool: "{76ce99c9-8e43-489a-9789-f27cc4424965}",
    nsIThreadPoolListener: "{ef194cab-3f86-4b61-b132-e5e96a79e5d1}",
    nsITimer: "{3de4b105-363c-482c-a409-baac83a01bfc}",
  };
  for (const [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  for (const name of [
    "nsIEventTarget",
    "nsIThread",
    "nsIThreadManager",
    "nsITimer",
    "nsIRunnablePriority",
  ]) {
    Assert.ok(Ci[name + "153"], name + "153");
    if (name in Ci) {
      Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
    }
  }
  // The 52 nsIRunnablePriority isn't scriptable.
  Assert.ok(!("nsIRunnablePriority" in Ci));
  Assert.equal(Ci.nsIRunnablePriority153.PRIORITY_NORMAL, 4);
});

add_task(function test_constants() {
  Assert.equal(Ci.nsIEventTarget.DISPATCH_NORMAL, 0);
  Assert.equal(Ci.nsIEventTarget.DISPATCH_SYNC, 1);
  Assert.equal(Ci.nsIEventTarget.DISPATCH_AT_END, 2);
  Assert.equal(Ci.nsIEventTarget.DISPATCH_FALLIBLE, undefined);
  Assert.equal(Ci.nsIEventTarget153.DISPATCH_FALLIBLE, 16);
  Assert.equal(Ci.nsIEventTarget153.DISPATCH_SYNC, 1, "inherited from 52");

  Assert.equal(Ci.nsIThread.DISPATCH_SYNC, 1);
  Assert.equal(Ci.nsIThread.QOS_PRIORITY_LOW, undefined);
  Assert.equal(Ci.nsIThread153.QOS_PRIORITY_LOW, 1);

  Assert.equal(Ci.nsIThreadManager.DEFAULT_STACK_SIZE, 0);

  Assert.equal(Ci.nsITimer.TYPE_ONE_SHOT_LOW_PRIORITY, undefined);
  Assert.equal(Ci.nsITimer153.TYPE_ONE_SHOT_LOW_PRIORITY, 5);
});

add_task(async function test_thread_manager() {
  const tm = Cc["@mozilla.org/thread-manager;1"].getService(
    Ci.nsIThreadManager
  );
  Assert.ok(tm.isMainThread);
  Assert.ok(tm instanceof Ci.nsIThreadManager153);
  Assert.equal(typeof tm.newThread, "function");

  const main = tm.mainThread;
  Assert.ok(main instanceof Ci.nsIThread);
  Assert.ok(main instanceof Ci.nsIThreadInternal);
  Assert.ok(main instanceof Ci.nsIThread153);
  Assert.ok(main instanceof Ci.nsIEventTarget);
  Assert.ok(main instanceof Ci.nsIEventTarget153);
  Assert.ok(main.isOnCurrentThread());
  Assert.ok(tm.currentThread.isOnCurrentThread());

  // The 52 dispatch with 52 flags.
  let ran = false;
  main.dispatch(() => {
    ran = true;
  }, Ci.nsIEventTarget.DISPATCH_NORMAL);
  tm.spinEventLoopUntil("test_nsIThread_52", () => ran);
  Assert.ok(ran);

  // newThread creates a thread that isn't the current one.
  const thread = tm.newThread(0);
  Assert.ok(thread instanceof Ci.nsIThread);
  Assert.ok(thread instanceof Ci.nsIThread153);
  Assert.ok(!thread.isOnCurrentThread());
  Assert.ok(!thread.QueryInterface(Ci.nsIThread153).isOnCurrentThread());
  thread.shutdown();
});

add_task(function test_timer() {
  const timer = Cc["@mozilla.org/timer;1"].createInstance(Ci.nsITimer);
  Assert.ok(!("name" in timer));
  Assert.ok("initWithCallback" in timer);
  return new Promise(resolve => {
    timer.initWithCallback(
      {
        notify(t) {
          Assert.equal(t, timer);
          resolve();
        },
      },
      1,
      Ci.nsITimer.TYPE_ONE_SHOT
    );
    const timer153 = timer.QueryInterface(Ci.nsITimer153);
    Assert.equal(typeof timer153.name, "string");
    Assert.equal(timer153.delay, 1);
  });
});
