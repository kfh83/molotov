// nsIObserverService is declared as in Firefox 52, without optional
// arguments; nsIObserverService153 keeps the later declaration (optional
// ownsWeak and someData, hasObservers). The observer service's class info lists
// nsIObserverService153 first, so its addObserver and notifyObservers resolve on
// every wrapper and two-argument calls keep working.

const TOPIC = "test-nsIObserverService-52";

function run_test() {
  Assert.equal(
    Ci.nsIObserverService.number,
    "{d07f5192-e3d1-11d2-8acd-00105a1b8860}"
  );
  Assert.notEqual(
    Ci.nsIObserverService153.number,
    Ci.nsIObserverService.number
  );

  const ifaces = Services.obs.QueryInterface(Ci.nsIClassInfo153).interfaces;
  Assert.equal(ifaces[0].number, Ci.nsIObserverService153.number);
  Assert.equal(ifaces[1].number, Ci.nsIObserverService.number);

  Assert.ok(Services.obs instanceof Ci.nsIObserverService153);
  Assert.ok(!("hasObservers" in Services.obs));

  const seen = [];
  const observer = {
    observe(subject, topic, data) {
      seen.push([topic, data]);
    },
  };

  Services.obs.addObserver(observer, TOPIC);
  Services.obs.notifyObservers(null, TOPIC);
  Services.obs.notifyObservers(null, TOPIC, "data");
  Services.obs.removeObserver(observer, TOPIC);
  Assert.deepEqual(seen, [
    [TOPIC, null],
    [TOPIC, "data"],
  ]);

  seen.length = 0;
  Services.obs.addObserver(observer, TOPIC, false);
  const enumerator = Services.obs.enumerateObservers(TOPIC);
  Assert.ok(enumerator.hasMoreElements());
  Services.obs.notifyObservers(null, TOPIC, "three");
  Services.obs.removeObserver(observer, TOPIC);
  Assert.deepEqual(seen, [[TOPIC, "three"]]);

  // A wrapper first reached through nsIObserverService in a fresh compartment
  // resolves the same members.
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  Assert.ok(
    Cu.evalInSandbox(
      `const obs = Components.classes["@mozilla.org/observer-service;1"]
         .getService(Components.interfaces.nsIObserverService);
       const o = { seen: 0, observe() { this.seen++; } };
       obs.addObserver(o, "${TOPIC}-sandbox");
       obs.notifyObservers(null, "${TOPIC}-sandbox");
       obs.notifyObservers(null, "${TOPIC}-sandbox", null);
       obs.removeObserver(o, "${TOPIC}-sandbox");
       o.seen == 2;`,
      sb
    )
  );
}
