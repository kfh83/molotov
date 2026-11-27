# Firefox 52.9 ESR front end on ESR 153

Donor: `G:/Source/firefox-52.9.0esr` (52.9.0). Host: `G:/Source/molotov` (`153.9.0esr`). Project tooling: `G:/Source/work`. Nothing from the earlier `G:/Source/firefox` transplant is reused: no code, scripts, probes or generated tables.

## Where things live

- `G:/Source/molotov` holds only the browser: donor imports, engine adaptations, build glue (`moz.build`, `jar.mn`, mozconfig) and the donor's own tests.
- `G:/Source/work` holds every Molotov-specific tool and its data: the import ledger and its verifier, the packaging audit, the CSS parse check, the XPT interface table and its generator, the add-on corpus manifest and scanner, the screen capture and comparison tools, reference captures from 52.9, run scripts and isolated test profiles. None of it is packaged or imported by the browser build.
- The donor tree is read-only. Tools read it; nothing writes to it.

## Rules

- **52 wins.** Where 52.9 ESR had a behavior (a look, a timing, a dialog, a data format, a startup order, a component boundary), the 52 behavior wins. Modern behavior is used only where 52 had none, or where 52's can't work anymore (dead server, removed OS API). Each exception gets a line in the exceptions list at the end of this file.
- **Real files, copied verbatim.** Every front-end file comes from the donor byte for byte, at its donor path, with its donor chrome/resource URL: XUL, XBL, JS, JSM, CSS, DTD, properties, images, manifests, preprocessor inputs. No rewrites into `.sys.mjs`, no custom elements standing in for bindings, no `legacy52/` side tree.
- **Native widget code also comes from the real 52 files** (`widget/windows/nsNativeThemeWin.cpp`, `nsUXThemeData.cpp`, `nsLookAndFeel.cpp`, the widget frames, the UA stylesheets). It's copied first; only lines that call engine APIs that no longer exist change, and each file keeps a reviewed list of those lines.
- **Adapt the engine, not the donor.** Missing behavior gets implemented in 153's loader, XPConnect, DOM, layout, widget and service layers.
- **No per-add-on fixes.** Add-on compatibility comes from a complete platform. A failure is fixed in the platform feature it hit.
- **Modern capabilities stay** where 52 says nothing: web platform, WebRender, TLS/PSM, media, sandboxing, accessibility, current WebExtensions.
- **One owner per store and per contract.** Never two writers for a profile file, never two registrations for a chrome URL or contract ID.
- **Commits:** short subject, no body. One feature or one import per commit: never several features in one. A verbatim import and its host adaptation are separate commits. A large import (a whole donor directory) is split by subsystem, each commit building on its own.
- Every item ends with a check against stock 52.9 ESR on a matching machine and an isolated profile. Never touch a real user profile.

## Phase 0: groundwork

- [x] In-tree mozconfig for this product, tests enabled, LF line endings enforced. `browser/config/mozconfigs/win64/molotov`; the build passes with it (via `G:/Source/work/mozconfig`, which adds toolchain bootstrap and pins Rust 1.94.1, the version ESR153's CI uses); `ENABLE_TESTS=1`; `G:/Source/work/tools/check_eol.py` rejects added CRLF outside verbatim imports.
- [x] Set up `G:/Source/work` (a plain directory, not a git repo) with a README of each tool's inputs and outputs.
- [x] Import ledger in `G:/Source/work`: donor path, target path, SHA-256, build condition, owning chrome URL or contract. Its verifier reads `G:/Source/firefox-52.9.0esr` and `G:/Source/molotov` and fails on a changed byte, a missing file or a duplicate owner.
- [x] Packaging audit tool in `G:/Source/work`: after a molotov build, list every registered chrome URL, resource alias and contract ID with the file that serves it. A donor file that's imported but never loaded counts as missing. `tools/audit_packaging.py`; on the unmodified build 35 chrome registrations, 26 resource aliases and 665 contracts (each traced to its `components.conf` and implementation), 0 problems.
- [x] Reference binaries: official Firefox 52.9.0 ESR win64 and win32 builds unpacked under `G:/Source/work/reference`, run only with isolated profiles under `G:/Source/work`.
- [ ] Reference VM matching the dev machine (Windows version, fonts, locale, DPI, theme) with the same 52.9 builds, for captures that must not depend on this machine's state. Needs the user to provide the VM.
- [x] Screen capture and DOM dump tools in `G:/Source/work` that work on both builds; reference captures stored there. 52.9: probe add-on DOM dump with XBL anonymous content, `reference/captures/win64/main-window.*`. Molotov: Marionette DOM dump with shadow roots, `captures/molotov/main-window.*` (Marionette's remote-control cue removed, recorded in the meta file). Both are screen captures at 1280x912 with the window confirmed in the foreground; near-blank images are rejected.
- [x] Record the donor's effective runtime config on a fresh profile: e10s on or off (`browser/extensions/e10srollout`), add-on multiprocess state, graphics backend, font backend, APZ, DPI mode. Results in `G:/Source/work/reference/runtime-config-*.json` and `e10s-plain-win64.json`, summarized under "Recorded 52.9 runtime configuration" below.
- [x] Inventory every `jar.mn`, `moz.build`, `.manifest` and preprocessor define the 52 Windows package uses. This list is the definition of "front end" for the gate in phase 14. `G:/Source/work/inventory/donor-frontend.json`, checked against the official win64 and win32 packages: all 5205 packaged files are owned by an inventory entry (4179 byte-identical, 131 preprocessed) or one of 10 listed build-generated rules; 0 unexplained.
- [x] Pipeline proof without importing anything: the ledger verifier passes on an unchanged fixture import and rejects a changed byte, a missing file and a duplicate owner (15 self-test cases); the packaging audit runs on the unmodified 153 build, lists its chrome URLs, resource aliases and contracts, and reports a ledger target that no served file comes from. The first real donor import belongs to phase 1, and the default theme package waits for the phase 8 gate.

### Recorded 52.9 runtime configuration

Official 52.9.0 ESR win64 and win32 on this machine (Windows build 26100, 96 DPI, AMD RX 6650 XT), fresh profiles:

- **e10s is on by default and switches off for legacy add-ons.** With no add-ons, three runs all got cohort `test` and `browser.tabs.remote.autostart.2 = true` (ESR's rollout threshold is 100% in `browser/extensions/e10srollout/bootstrap.js`). With a restartless add-on marked `multiprocessCompatible=true`, still on (`addons-setesrA-test`). With one marked `false`, the next start has `extensions.e10sBlockedByAddons = true`, cohort `disqualified-test`, `multiprocessBlockPolicy = 7`, and content in the parent process. Molotov must reproduce this switch, not pick one mode.
- **APZ follows e10s:** on with remote tabs, off without. `apz.allow_zooming = false`.
- **Graphics:** Direct3D 11 compositor, Direct2D 1.1 content and canvas (`direct2d1.1,skia,cairo`), DirectWrite text (DWrite reports the OS version).
- **Window:** device pixel ratio 1 at 96 DPI, tabs in titlebar, menubar autohidden, default window 1280x920 on this screen.

## Phase 1: engine support the front end needs

### JavaScript and XPCOM

- [ ] `Cu.import` of `.jsm` with `EXPORTED_SYMBOLS`, one shared instance per URL, for all privileged callers. Modern `.sys.mjs` keeps working beside it. Ported from 52's `mozJSComponentLoader` into `mozJSModuleLoader`: per-module globals by default, `jsloader.reuseGlobal` with `FakeBackstagePass` scope objects; `Cu.isModuleLoaded`, `Cu.unload`. Gate: donor `js/xpconnect/tests/unit` import tests (`test_bogus_files`, `test_bug408412`, `test_import_fail`, `test_recursive_import` pass verbatim; `test_isModuleLoaded` and `test_unload` need `ISO8601DateUtils.jsm` and `NetUtil.jsm` from the 52 module set) and jsapi-test `testScriptedCallerWithEnvironment` (passes).
- [x] JS syntax 52 accepted in privileged code that later engines dropped, as used by the shipped chrome. Measured on the shipped 52.9 win64 chrome (`G:/Source/work/tools/measure_js_syntax.py`, 6350 script pieces from `.js`/`.jsm`, XBL bodies and fields, inline XUL/XHTML scripts and handlers; result in `inventory/js-syntax-52.json`): legacy (non-`function*`) generators with `next`/`send`/`throw`/`close` and `StopIteration` (11 files), conditional `catch (e if …)` (9), `[for (x of y) …]` array comprehensions (2); `for each` and expression closures only in comments. E4X, sharp variables and `let` blocks were already gone before 52 and are not restored. Restored in SpiderMonkey behind the `legacyChromeSyntax` realm option, set for system-principal globals (`xpc::InitGlobalObjectOptions`, `Cu.Sandbox`): conditional catch (desugared in the parser), legacy generators with 52's prototype (`next`/`send`/`throw`/`close`, `@@iterator` for `for-of`), `StopIteration` resolved lazily per global and mapped to the target global's own object across compartments, array comprehensions with 52's scoping and `Reflect.parse` shape. `measure_js_syntax.py --legacy` parses all 6350 pieces (`inventory/js-syntax-52-legacy.json`). Tests: `js/src/jit-test/tests/legacy-chrome-syntax/`, `test_legacy_chrome_syntax.js`.
- [x] The rest of the legacy JS 52 accepted, behind `legacyChromeSyntax`, whether or not current donor chrome or the add-on corpus uses it (checked against donor `js/src`: `Parser.cpp`, `BytecodeEmitter.cpp`, `jsiter.cpp`, `Iterator.js`): expression closures (`function (x) x * 2`, also getters and setters); `for each (… in …)`; `__iterator__`, `Iterator(obj, keyOnly)` and `for-in` over legacy generators, iterated lazily by value as 52 did (every chrome `for-in` runs through the self-hosted `LegacyForIn` generator); generator comprehensions `(for (x of y) …)`, called with the enclosing `this`, with 52's `GeneratorExpression` `Reflect.parse` shape. 52 had already dropped the JS1.7 forms `[e for (x in y)]` / `(e for (x in y))`. Tests: `expression-closures.js`, `for-each-and-iterator.js`, `generator-comprehensions.js` in `js/src/jit-test/tests/legacy-chrome-syntax/`.
- [x] `Object.prototype.toString` falls back to the JSClass name for objects without a builtin tag (52 behavior, removed in bug 1277801): `[object BackstagePass]` module globals (the system global's JS class name is `BackstagePass` again), `[object FakeBackstagePass]` under `jsloader.reuseGlobal`, `[object Generator]`, `[object StopIteration]`. Tests: `basic/object-tostring-class-name.js`, `test_classname_tostring.js`, `test_classname_tostring_reuse.js`; the test262/non262 cases expecting 153's answer are marked `fails` in `js/src/tests/jstests.list`.
- [x] JS component loading as in 52: `.manifest` `component`/`contract`/`category` lines, `NSGetFactory`, `XPCOMUtils.generateNSGetFactory`, `XPCOMUtils.defineLazy*`, startup categories (`app-startup`, `profile-after-change`). Restored: manifest lines, `KnownModule`, the `module-loader` category with `@mozilla.org/moz/jsloader;1`, `service,` values in startup categories, 52's `nsIFactory` (IID `00000001-…-46`, `createInstance(aOuter, iid)`, `lockFactory`) and `nsIComponentManager.createInstance[ByContractID]` with `aDelegate`, scriptable; `NS_ERROR_NO_AGGREGATION`. Tests: `test_legacy_js_component.js`, `test_mockRegistrar.js`, gtest `RacingServiceManager`; `G:/Source/work/tests/run_startupcat_test.py` (real start; component built with the donor's `XPCOMUtils.jsm` read in place). `XPCOMUtils.jsm` at its 52 URL comes with the 52 module set.
- [ ] `loadSubScript` scopes and charset handling, `Cu.Sandbox` options, `Cu.evalInSandbox`, `Components.utils.*` members that 52 chrome calls.
- [ ] Interfaces: build a table of every interface, IID and method signature 52 built, from the donor's IDL sources (`XPIDL_SOURCES`, parsed with the donor's xpidl parser; the shipped 52.9 typelibs only as a cross-check). Diff against 153's IDL: identical, changed signature, removed. Every removed interface comes back as real XPIDL with its 52 IID, whether or not current donor chrome or the add-on corpus calls it. Changed ones get the 52 name and signature back and the modern one is renamed.
  - Table: `G:/Source/work/tools/interface_table.py` → `inventory/interfaces-52-vs-153.json`, from IDL sources only (donor parser ported as `tools/xpidl52.py`; host walk matches the obj-dir xpidl deps exactly). 1492 interfaces built by 52 for win64: 231 identical, 568 changed, 693 removed; 463 exist only in 153. 179 changed ones gained `builtinclass`, which blocks JS implementations; for 50 that is the only change. `nsIComponentManager` still differs (`builtinclass`, missing `add`/`removeBootstrappedManifestLocation`, extra `getComponentESModules`). 52 IIDs reused under new names (`iid_52_used_in_host_by`, e.g. `nsIIdleService` → `nsIUserIdleService`) and 213 donor IDLs with dependencies missing in the host are listed for the restore.
  - Convention for changed interfaces (all 568, including those whose difference scripts cannot see): the interface comes back exactly as 52 declared it (byte for byte), with its 52 name and IID; 153's declaration becomes `nsIFoo153` with a fresh IID; native classes implement both (52 methods delegating to the 153 ones where signatures differ). Callers that use a member or signature only 153 has move to the `153` name; callers using only 52-shaped members stay. A 153 member whose JS name matches a 52 member with a different signature is named `<name>153` (C++ name kept with `binaryname`), since flattened XPConnect wrappers resolve a name through whichever interface joined first. Where restoring a renamed 52 dependency makes the 153 declaration identical to 52's, there is no split (`nsIMemoryReporter`: 52's `nsIMemoryReporterCallback` is back, `nsIHandleReportCallback` is a C++ typedef). Documented variants: `nsISupports` cannot be split (every interface derives from it), so 52's file comes back whole with a hand-written `nsISupportsBase.h` matching 153's generated class; `nsIEventTarget153` derives from the 52 `nsIEventTarget` so ~1100 C++ references and ~30 IDL parameters keep one base; `nsIException153`/`nsISupportsPrimitive153` are served by the 52 pointer (their vtables are prefixes). Restored by area (xpcom, netwerk, dom, toolkit, ...), each family with its implementations, callers and a test in one commit that builds. Recipe: `G:/Source/work/docs/interface-restore.md`. Done, xpcom complete (60): `nsIProcess`, `nsIProperties`, `nsIConsoleMessage`, `nsIConsoleService`, `nsIINIParser`, `nsIINIParserWriter`, `nsIINIParserFactory`, `nsIXULAppInfo`, `nsIMemoryReporter`, `nsIMemoryReporterManager`, `nsIMemoryInfoDumper`, `nsICycleCollectorHandler`, `nsIDebug2`, `nsISimpleEnumerator`, `nsIStringEnumerator`, `nsIUTF8StringEnumerator`, `nsIArray`, `nsIArrayExtensions`, `nsIMutableArray`, `nsIVariant`, `nsIWritableVariant`, `nsICategoryManager`, `nsIObserverService`, `nsIPersistentProperties`, `nsIWindowsRegKey`, `nsIBlocklistService`, `nsIFile`, `nsILocalFileWin`, `nsIDirectoryEnumerator`, `nsIXULRuntime`, `nsICrashReporter`, `nsIGIOService`, `nsIGIOMimeApp`, `nsISupports`, `nsIWeakReference`, `nsIException`, `nsIStackFrame`, `nsIClassInfo`, `nsIComponentManager`, `nsIComponentRegistrar`, `nsISupportsPrimitive`, `nsIInputStream`, `nsIOutputStream`, `nsISeekableStream`, `nsIBinaryInputStream`, `nsIBinaryOutputStream`, `nsIConverterInputStream`, `nsIConverterOutputStream`, `nsIMultiplexInputStream`, `nsIStringInputStream`, `nsIEventTarget`, `nsIIdlePeriod`, `nsIRunnablePriority`, `nsIThread`, `nsIThreadInternal`, `nsIThreadObserver`, `nsIThreadManager`, `nsIThreadPool`, `nsIThreadPoolListener`, `nsITimer`. Restored along the way: removed `nsIPluginTag`/`nsIFakePluginTag` (IDL only), `nsILocalFile`, `nsSupportsID` with its 52 `@mozilla.org/supports-id;1` component. Rust `RunnableFunction` implements only `nsIRunnablePriority153` (`#[xpcom]` cannot implement two interfaces declaring `GetPriority`; C++ queries only the 153 one).
  - IDL compiler support for 52's declarations: 52's root types `bool` and `DOMString` are back in `nsrootidl.idl`; `[ptrsized]` natives (function or data pointers such as `nsWriteSegmentFun`, `HKEY`) no longer require `builtinclass`; `[notxpcom]`/`[nostdcall]` members are accepted on interfaces without `builtinclass`, and the typelib marks such interfaces and their children `builtinclass` so JS cannot implement them (calling-convention safety; 52 let JS try).
  - `builtinclass` only (50, audited in `inventory/builtinclass-audit.json`): 44 done (13 safe ones, 16 `nsISupports*` primitives with their parent, `nsICommandManager`, `nsIZipEntry`, `nsIDOMWindow`, `nsIUUIDGenerator`, `nsINestedURI`, `nsINetAddr`, `nsIFileMetadata`, and the stream ones `nsIAsyncInputStream`, `nsIAsyncOutputStream`, `nsIObjectInputStream`, `nsIObjectOutputStream`, `nsIInputStreamTee`, `nsIUnicharInputStream`, `nsIStreamBufferAccess`, `nsIFileOutputStream`), each with the engine checks a script implementation needs; `test_js_implementable_interfaces.js`. Function-pointer natives carry `[ptrsized]`; `nsIObjectInputStream`/`nsIObjectOutputStream` stay not script-implementable through the typelib flag. Left: the storage statements (with their changed parents), `nsIUDPMessage`, `nsPIDNSService`, `nsPISocketTransportService` (with netwerk).
  - Open 52 behaviors behind restored interfaces (adapters exist, behavior differs): `nsICrashReporter.annotateCrashReport` rejects keys missing from 153's `CrashAnnotations.yaml` (52 accepted any key, and its front end uses its own); `nsIFile.followLinks` does nothing because 153 removed Windows shortcut resolution; `nsIXULRuntime.lastRunCrashID` is always empty; the 52 `nsIBlocklistService` queries spin the event loop over 153's asynchronous blocklist.
  - `nsIURI` (netwerk, decided): the 52 setters follow 52's `nsIMutable` model, frozen at the JS→native boundary. A URI created by JS (`newURI`, `clone`) is mutable and its setters change it in place; the first time native code receives or stores it, it becomes immutable and later setters throw `NS_ERROR_ABORT`, as on 52's frozen URIs. 153's immutable-URI invariants (hash keys, cached values, cross-thread sharing) hold for every URI native code holds.
  - Vtable check: `G:/Source/work/tools/vtable_audit.py` compares every interface's typelib order with clang's MS-ABI vtable dump; all 1321 checkable interfaces match (the header generator keeps a `%{C++` block behind the virtuals it overloads, which 52's `nsIEventTarget` needs).
- [ ] 52 error codes (`Cr.*`, `nsresult`): 86 of 52's 476 names are missing from 153's `ErrorList.py` (`NS_ERROR_XBL_BLOCKED`, `NS_ERROR_DOM_*`, HTML parser, FTP, ...). Restore each with its 52 module and value where 153 has not reused it; list collisions. Done: `NS_ERROR_FILE_TARGET_DOES_NOT_EXIST`, `NS_ERROR_FILE_DISK_FULL`.
- [ ] `nsIDOM*` interfaces 52 still had (`nsIDOMElement`, `nsIDOMNode`, `nsIDOMWindow`, `nsIDOMXULElement`, ...) with working QI and `instanceof` from chrome.
- [ ] Old JSM module set at its 52 URLs (`resource://gre/modules/*.jsm`, `resource:///modules/*.jsm`): `Services.jsm`, `XPCOMUtils.jsm`, `Task.jsm`, `Promise.jsm`, `osfile.jsm`, `Preferences.jsm`, and every other module the donor imports, all verbatim.

### XUL, XBL and layout

- [ ] XBL 1.0 from donor `dom/xbl` including `builtin/win` key bindings, `<handlers>`, `<resources>`, `<implementation>` fields and properties, `xbl:inherits`, `<children includes>`, `-moz-binding` from chrome and UA sheets. Gate: donor `dom/xbl/test` chrome tests.
- [ ] XUL overlays (`chrome.manifest` `overlay`, `document.loadOverlay`), `<?xul-overlay?>`, broadcasters/observes, `commandDispatcher`, `persist` through `xulstore.json`.
- [ ] XUL box layout and the elements 52 used: box, stack, deck, grid, listbox, tree, menulist, scale, progressmeter, splitter, resizer, statusbar, toolbar, toolbaritem, toolbarpalette.
- [ ] Box objects 52 exposed (`boxObject`, tree, menu, popup, scroll, container/browser).
- [ ] RDF and XUL templates from donor `rdf/` and `dom/xul/templates`, plus `localstore.rdf` to `xulstore.json` migration.
- [ ] Donor CSS syntax in Servo: every `-moz-appearance` value 52 used, `-moz-binding`, `:-moz-lwtheme*`, `:-moz-window-inactive`, `:-moz-system-metric`/`-moz-windows-*` media queries, `-moz-image-region`, `-moz-box-*`, `-moz-border-*-colors`, `@-moz-document` in chrome, and anything else the donor sheets contain. Gate: parse every donor `.css` with zero dropped declarations.

### Process model and content communication

- [ ] Message managers: global, window, browser (frame) and process managers; `loadFrameScript`, `loadProcessScript`, `sendAsyncMessage`, `sendSyncMessage`, `sendRpcMessage`, CPOW-free paths, `messagemanagergroup`. Built on 153's browsing contexts and processes.
- [ ] `<browser remote="true">` and non-remote browsers with donor `remote-browser.xml` / `browser.xml`, `RemoteWebProgress`, `RemoteController`, `RemoteFinder`, `RemoteSecurityUI`, `SelectParentHelper`.
- [ ] Frame scripts the donor loads: `browser-child.js`, `browser-content.js`, `select-child.js`, `tab-content.js`, `content.js`, `content-sessionStore.js`, `content-UITour.js`, `manifestMessages.js`, `social-content.js`, process script `process-content.js`, PDF.js child bootstrap through `Services.ppmm`.
- [ ] Remoteness switches during navigation and restore. Late messages from a replaced frame loader must not reach the new one.
- [ ] Context menu target, page info, view source, find, printing and form fill must act on the clicked frame, including cross-site subframes.
- [ ] Process model as recorded in phase 0: remote tabs by default, and content in the parent process on the next start once an enabled add-on is not `multiprocessCompatible` (`extensions.e10sBlockedByAddons`, `multiprocessBlockPolicy`), with APZ following. Keep Fission-era site isolation underneath remote tabs if donor-visible behavior doesn't change, otherwise list it as an exception.

### Native widgets, OS styling and text

- [ ] Replace host `widget/windows` theme, look-and-feel and UX theme files with the 52 ones: `nsNativeThemeWin`, `nsUXThemeData`, `nsUXThemeConstants`, `nsLookAndFeel`, plus `widget/nsNativeTheme`, `nsXPLookAndFeel`.
- [ ] Window frame: 52 `nsWindow` non-client handling, tabs in titlebar (`browser-tabsintitlebar.js`), Aero glass and Windows 8/10 frame colors (`Windows8WindowFrameColor.jsm`), caption buttons, window shadows, popup shadows.
- [ ] 52 form-control frames and UA sheets: `layout/style/res/forms.css`, `html.css`, `ua.css`, `quirk.css`, `xul.css`, `minimal-xul.css`, `scrollbars`, `layout/forms` frames. Modern-only elements go into a separate sheet that never overrides a 52 rule.
- [ ] `<select>` popups, date/time pickers (`datetimebox.xml`, `datetimepopup.xml`, `DateTimePickerHelper.jsm`), color picker, file input, number input spinners as in 52.
- [ ] Scrollbars: native classic scrollbars, no overlay scrollbars, 52 sizes.
- [ ] Scrolling: 52 smooth scroll and wheel settings, APZ as the donor ran it (recorded in phase 0).
- [ ] Text: font backend selection as 52 (`gfxWindowsPlatform::CreatePlatformFontList`: DirectWrite when supported, GDI fallback), 52 ClearType settings, font prefs (`font.name-list.*`, `font.size.*`), system fonts for menus and dialogs. ClearType must survive on every surface where 52 had it, including sidebars and lightweight-theme backgrounds.
- [ ] DPI: per-monitor aware as 52's manifest declares (`True/PM`); 52 device-pixel and `layout.css.devPixelsPerPx` rules.
- [ ] High contrast, `prefers-color-scheme` (52 had none: report light), `accent-color` and `scrollbar-color` (ignored on native parts).
- [ ] IME (`WinIMEHandler`, TSF/IMM32 as 52 chose), focus rings and keyboard cues, access keys, alt-key menubar, context menu on mouse up.
- [ ] Native dialogs: file picker, print dialog, color picker, alerts (`toolkit/components/alerts`, 52 used its own XUL alert slider on Windows unless system alerts were enabled).
- [ ] System integration: jump lists (`WindowsJumpLists.jsm`), taskbar tab previews (`WindowsPreviewPerTab.jsm`, `browser-tabPreviews.xml`), drag and drop, sounds, cursors, default-browser check.
- [ ] Widget reference set: every XUL widget and HTML control in every state, chrome and content, 96/120/144 DPI, default and high-contrast themes, compared with 52 by geometry and pixels.

## Phase 2: toolkit chrome (`toolkit/content`, `toolkit/themes/windows`)

- [ ] Bindings in `toolkit/content/widgets`: autocomplete, browser, remote-browser, button, checkbox, colorpicker, datetimebox, datetimepicker, datetimepopup, dialog, editor, expander, filefield, findbar, general, groupbox, listbox, menu, menulist, notification, numberbox, optionsDialog, popup, preferences, progressmeter, radio, resizer, richlistbox, scale, scrollbar, scrollbox, spinbuttons, splitter, stringbundle, tabbox, text, textbox, toolbar, toolbarbutton, tree, videocontrols, wizard; plus `spinner.js`, `timekeeper.js`, `timepicker.js`.
- [ ] Shared chrome scripts: `globalOverlay.js`, `editMenuOverlay.*`, `viewZoomOverlay.js`, `contentAreaUtils.js`, `findUtils.js`, `finddialog.*`, `treeUtils.js`, `customizeToolbar.*`, `macWindowMenu.*`, `XPCNativeWrapper.js`, `TopLevelVideoDocument.js`.
- [ ] Stylesheets: `xul.css`, `minimal-xul.css`, `autocomplete.css`, `menulist.css`, `textbox.css`, `plugins.css`, `customizeToolbar.css`.
- [ ] Toolkit themes: `toolkit/themes/windows/global` and `toolkit/themes/windows/mozapps`, `toolkit/themes/shared`, with 52's skin selection by OS version.
- [ ] Toolkit modules the chrome uses: `BrowserUtils`, `CharsetMenu`, `Finder`/`FinderHighlighter`/`FinderIterator`, `InlineSpellChecker`, `PageMenu`, `PopupNotifications`, `LightweightThemeConsumer`, `WindowDraggingUtils`, `SelectContentHelper`/`SelectParentHelper`, `ResetProfile`, `Troubleshoot`, `NewTabUtils`, `PrivateBrowsingUtils`, `ShortcutUtils`, `secondscreen`, `sessionstore` helpers, and the rest of `toolkit/modules`.

## Phase 3: toolkit components with UI

- [ ] Prompts and dialogs: `toolkit/components/prompts` (`commonDialog`, tab-modal prompts), `filepicker` XUL fallback, `apppicker`, `toolkit/mozapps/handling` (protocol handler chooser), helper-app dialog `unknownContentType.xul`.
- [ ] Password manager UI: `passwordmgr` content (saved logins dialog, notification-bar and doorhanger prompts, autocomplete), `logins.json`.
- [ ] Form history and autocomplete: `satchel`, `autocomplete`, `xpfe/components/autocomplete`, `formautofill`.
- [ ] Downloads (toolkit): `toolkit/mozapps/downloads` (`downloads.xul`, `unknownContentType.xul`, `DownloadProgressListener.js`) and `toolkit/components/jsdownloads`.
- [ ] Print UI: `toolkit/components/printing` (print preview toolbar, page setup, progress), `PrintUtils.js`.
- [ ] View source: `viewSource.xul`, `viewPartialSource.xul`, `ViewSourceBrowser.jsm`, line wrap and syntax highlight prefs.
- [ ] Find bar and type-ahead find (`typeaheadfind`).
- [ ] Reader mode (`toolkit/components/reader`), narrate (`toolkit/components/narrate`).
- [ ] Thumbnails (`thumbnails`), used by new tab and tab previews.
- [ ] Cookie dialog (`toolkit/components/cookie`), `viewconfig` (about:config), alerts.
- [ ] Update UI: `toolkit/mozapps/update` (`updates.xul` wizard, `history.xul`), with the update service pointed at a working or disabled server (exception list).
- [ ] Profile UI: `toolkit/profile` (Profile Manager, `profileSelection.xul`), `resetProfile.xul`, `resetProfileProgress.xul`.
- [ ] Crash reporter UI: `toolkit/crashreporter` content, about:crashes, tab-crashed page.
- [ ] Plugin problem UI: `toolkit/pluginproblem` bindings (click-to-play overlay, crashed, blocked).
- [ ] Master password and certificate UI: `security/manager/pki/resources` (certificate manager, viewer, exceptions dialog, device manager, client auth, download cert), `toolkit/mozapps/preferences` (change and remove master password).

## Phase 4: toolkit about: pages

- [ ] about:about, about:addons, about:buildconfig, about:cache (`aboutcache`), about:checkerboard, about:config, about:crashes, about:credits, about:license, about:logo, about:memory, about:mozilla, about:neterror (`docshell/resources/content/netError.xhtml`), about:networking, about:newaddon, about:performance, about:plugins, about:profiles, about:rights, about:serviceworkers, about:support, about:telemetry, about:webrtc, about:srcdoc, about:debugging (with phase 11).
- [ ] Each page: donor markup, script and CSS, served by the URL flags 52 used. Any CSP the host imposes on these pages gets a per-URI exemption in the engine, not an edit to the page.

## Phase 5: browser window (`browser/base/content`)

- [ ] `browser.xul` and its includes: `browser-doctype.inc`, `browser-sets.inc`, `browser-menubar.inc`, `browser-context.inc`, `browser-charsetmenu.inc`, `browserMountPoints.inc`, `global-scripts.inc`, `popup-notifications.inc`, `tab-shape.inc.svg`.
- [ ] `browser.js` and every subscript: addons, captive portal, ctrl-tab, customization, data-submission info bar, devedition, feeds, fullscreen and pointer lock, full zoom, FxA, gestures, media, places, plugins, refresh blocker, safebrowsing, sidebar, social, sync UI, tabs in titlebar, thumbnails, tracking protection.
- [ ] `browser.css`, `tabbrowser.css`, `contentSearchUI.*`, `usercontext.svg`.
- [ ] Tabbrowser: `tabbrowser.xml` (tabs, tab strip scrolling, tab drag and tear-off, pinned tabs, tab close, tab audio indicators, container tabs, `browser-tabPreviews.xml` ctrl-tab and all-tabs), `urlbarBindings.xml`.
- [ ] Location bar: urlbar autocomplete popup, one-off search buttons, identity block, tracking protection icon, page actions of 52 (bookmark star, reader view, Pocket), `URLBarZoom.jsm`.
- [ ] Navigation toolbar and menus: back/forward with history dropdown, reload/stop, home, downloads button, bookmarks menu button, hamburger panel, menubar, context menus (`nsContextMenu.js`), Help menu (`baseMenuOverlay.xul`).
- [ ] Notification bars and doorhangers: popup blocker, plugin, geolocation, WebRTC (`webrtcIndicator.xul`), install, password, permission prompts (`PermissionUI.jsm`, `SitePermissions.jsm`), EME/DRM.
- [ ] Control center / identity panel (`browser/components/controlcenter`), site permissions, connection security.
- [ ] Sidebars: bookmarks, history, synced tabs, web panels (`web-panels.xul`), `browser-sidebar.js`.
- [ ] Other windows and dialogs: About dialog (`aboutDialog.xul`, app updater), Page Info (`pageinfo/`: general, media, permissions, security, feeds), Clear Recent History (`sanitize.xul`, `sanitizeDialog.js`, `Sanitizer.jsm`), Safe Mode (`safeMode.xul`), hidden window, `downloadManagerOverlay.xul`, `softwareUpdateOverlay.xul`, `viewSourceOverlay.xul`, `win6BrowserOverlay.xul`, `report-phishing-overlay.xul`.
- [ ] Browser about: pages: about:home (`abouthome/`), about:newtab (`newtab/`, `AboutNewTab.jsm`, `DirectoryLinksProvider.jsm`), about:accounts (`aboutaccounts/`), about:healthreport, about:blocked, about:certerror, about:neterror (browser version `aboutNetError.xhtml`), about:robots, about:tabcrashed, about:socialerror, about:providerdirectory, about:feeds, about:privatebrowsing, about:sessionrestore, about:welcomeback, about:searchreset, about:sync-tabs, about:preferences, about:downloads, about:reader.
- [ ] Sync UI: `sync/` (setup wizard, add device, customize, generic change, aboutSyncTabs) and `browser-syncui.js`, against a disabled or local Sync server (exception list).
- [ ] Social API UI (`browser-social.js`, `Social.jsm`, `SocialService.jsm`) or listed as removed with reason.
- [ ] Browser modules in `browser/modules`: ContentClick, ContentCrashHandlers, ContentLinkHandler, ContentObservers, ContentSearch, ContentWebRTC, E10SUtils, Feeds, FormSubmitObserver, FormValidationHandler, HiddenFrame, LaterRun, NetworkPrioritizer, PluginContent, ProcessHangMonitor, ReaderParent, RecentWindow, RemotePrompt, TransientPrefs, offlineAppCache, webrtcUI, CastingApps, AttributionCode, and the telemetry modules (kept but inert, telemetry upload off).

## Phase 6: browser components (`browser/components`)

- [ ] Startup and glue: `nsBrowserGlue.js`, `nsBrowserContentHandler.js`, `distribution.js`, `BrowserComponents.manifest`, `dirprovider`, `nsIBrowserGlue.idl`, `nsIBrowserHandler.idl`. Host startup duties with no 52 counterpart move into an engine module that never touches donor chrome.
- [ ] CustomizableUI (`customizableui/`): `CustomizableUI.jsm`, widgets, customize mode, `panelUI` (hamburger menu), overflow panel, toolbar binding, `browser.uiCustomization.state` version 6. The host's version 24 state is not read.
- [ ] Session store (`sessionstore/`): `SessionStore.jsm`, `SessionFile.jsm` with `sessionstore.js`, `recovery.js`, backups, `content-sessionStore.js`, restore after crash, undo close tab and window, about:sessionrestore, about:welcomeback.
- [ ] Places UI (`places/`): Library (`places.xul`), bookmark properties, edit-bookmark panel, move bookmarks, bookmarks and history sidebars, bookmark toolbar and menus (`browserPlacesViews.js`, `menu.xml`, `tree.xml`, `treeView.js`, `controller.js`), import/export, backups, smart bookmarks, live bookmarks.
- [ ] Downloads (`downloads/`): downloads panel, indicator, Library downloads view, about:downloads.
- [ ] Preferences (`preferences/`): in-content panes (General, Search, Content, Applications, Privacy, Security, Sync, Advanced, Containers) and every subdialog (application manager, blocklists, colors, connection, containers, cookies, do-not-track, fonts, languages, permissions, sanitize, select bookmark, translation, handlers binding).
- [ ] Search (`search/`): search bar binding, engine manager dialog, one-off buttons, `nsSearchService.js` with `search.json.mozlz4`, 52's bundled searchplugins and their order.
- [ ] Feeds (`feeds/`): feed preview page, subscribe handlers, web content handler registration.
- [ ] Migration (`migration/`): import wizard and migrators for browsers that still exist (Chrome, Edge, IE, Safari); dead sources listed in exceptions.
- [ ] Shell (`shell/`): default-browser check and setting, set desktop background dialog.
- [ ] Private browsing (`privatebrowsing/`): about:privatebrowsing, private window indicator, per-window private state.
- [ ] Containers (`contextualidentity/`, `originattributes/`): container tabs UI, menus, colors and icons, preferences pane.
- [ ] Control center (`controlcenter/`), about redirector (`about/`), safebrowsing UI (`safebrowsing/`), synced tabs (`syncedtabs/`), translation infobar (`translation/`, with a working or disabled backend), UITour (`uitour/`, inert), self support (`selfsupport/`, disabled), newtab (`newtab/`).
- [ ] WebExtension browser APIs (`browser/components/extensions`): `ext-browserAction`, `ext-pageAction`, `ext-contextMenus`, `ext-tabs`, `ext-windows`, `ext-bookmarks`, `ext-history`, `ext-sessions`, `ext-commands`, `ext-omnibox`, with their popups and panels styled by the donor CSS. Modern WebExtension APIs the host has and 52 didn't get adapters onto the 52 window (phase 9).

## Phase 7: system add-ons (`browser/extensions`)

- [ ] PDF.js viewer (52 version, content-process bootstrap).
- [ ] Pocket (decide: working, or removed and listed).
- [ ] Form autofill, webcompat, FlyWeb, aushelper, e10srollout: each one imported as shipped, or listed as removed with the reason.

## Phase 8: add-ons

- [ ] AddonManager and XPIProvider from 52 (`toolkit/mozapps/extensions/internal/*.jsm`, `extensions.json`), owning every install, ID, update and enabled state, including modern WebExtensions registered through it.
- [ ] Default theme gate: the 52 `{972ce4c6-7e08-4474-a285-3208198ce6fd}` package (`browser/app/profile/extensions/moz.build`, its `moz.build`, `install.rdf.in`) imported, built to `dist/bin/browser/extensions/{972ce4c6-7e08-4474-a285-3208198ce6fd}/install.rdf`, listed in Add-ons > Appearance as "Default" / "The default theme." from `browser.properties`, selected as `classic/1.0`, and the host's `default-theme@mozilla.org` not installed. Same phase and gate as the 52 AddonManager, not before it; the theme's verbatim import, its build wiring and the AddonManager import stay separate commits that each build.
- [ ] Add-ons Manager UI: `extensions.xul` (extensions, appearance, plugins, languages, services, discover pane), `about.xul`, `update.xul`, `blocklist.xul`, `list.xul`, `eula.xul`, `newaddon.xul`, `xpinstallConfirm.xul`, `gmpPrefs.xul`, `pluginPrefs.xul`, `setting.xml`, `extensions.xml`.
- [ ] Install paths: install doorhangers, `InstallTrigger`, drag-drop and file-open install, sideloading from profile and app directories, distribution add-ons, system add-ons.
- [ ] Add-on types 52 supported: overlay (restart-required) XUL extensions with `install.rdf`, `chrome.manifest` and XPT; bootstrapped (restartless) add-ons; Add-on SDK (`addon-sdk/`, CommonJS `require`); embedded WebExtensions in hybrid add-ons; 52 WebExtensions; complete themes; lightweight themes and Personas (`LightweightThemeManager`, `defaultthemes/`); dictionaries; language packs; plugins list; GMP plugins.
- [ ] Multiprocess compatibility shims as in 52 (`toolkit/components/addoncompat`), or a documented replacement if CPOWs can't come back safely.
- [ ] Signing: keep the host's checks configurable as 52 ESR had them (`xpinstall.signatures.required`), listed as an exception if changed.
- [ ] Blocklist UI and data source (dead server: local data, exception list).
- [ ] Add-on corpus: hash-pinned unmodified 52-compatible XPIs of every type above, kept with their manifest in `G:/Source/work`, run through install, enable, use every UI entry point, disable, update, uninstall, restart. Native binary components excluded. The `G:/Source/work` scanner checks every corpus file against the phase 1 interface table on every molotov commit. `measure_js_syntax.py --legacy` over the corpus must report zero failures.
- [ ] Donor add-on tests as gates: `toolkit/mozapps/extensions/test` xpcshell and browser tests (`test_bootstrap*.js`, `test_theme.js`, `test_webextension*.js`, `test_multiprocessCompatible.js`, ...).

## Phase 9: modern capabilities through adapters

- [ ] WebExtension adapter: host `ext-*.js` APIs that 52 lacked work against the 52 tabbrowser, CustomizableUI, SessionStore and Places, without edits to donor files.
- [ ] Platform prompts the host raises (permissions, WebRTC, fullscreen, pointer lock, autoplay, storage access, credential prompts) render through 52 doorhangers and notification bars.
- [ ] Media: PiP and modern codecs either surface through 52 UI or stay hidden; EME/DRM prompts through the 52 doorhanger.
- [ ] Security UI for things 52 didn't know (HTTPS-only errors, new certificate errors, CORP/COEP blocks) mapped onto 52 error pages.

## Phase 10: themes, branding, locales

- [ ] `browser/themes/windows` and `browser/themes/shared` (Australis), including devedition theme assets, `communicator` skin.
- [ ] Branding: `browser/branding/official` (and unofficial, nightly, aurora for completeness), icons, `brand.dtd`/`brand.properties`, About dialog art.
- [ ] Locales: `browser/locales`, `toolkit/locales`, `dom/locales`, `netwerk/locales`, `security/manager/locales`, `services/sync/locales`, `devtools` locales, en-US first, with `bookmarks.html`, searchplugins and region.properties from 52.
- [ ] Default prefs: 52 `browser/app/profile/firefox.js` and `modules/libpref/init/all.js` values win for every pref the donor sets. Engine-only prefs go in one separate file.
- [ ] Profile defaults: `browser/app/profile` (`prefs.js` seeds, `bookmarks.html`, `xulstore.json`).

## Phase 11: developer tools

- [ ] Decide: 52 DevTools client (`devtools/client`: inspector, console, debugger, network, style editor, performance, memory, storage, responsive mode, WebIDE, scratchpad, about:debugging) against a server that understands the 153 engine, or host DevTools styled and hosted inside the 52 window. List the choice as an exception if it isn't the 52 client.
- [ ] Browser Console and Browser Toolbox for chrome debugging of donor code and legacy add-ons.

## Phase 12: plugins

- [ ] NPAPI host as 52 ESR (all plugins, not Flash-only; `plugin.load_flash_only=false`), plugin process, click-to-play, about:plugins, plugin crash UI. 32/64-bit availability recorded. Exception list for anything that can't run.

## Phase 13: profile data and migration

- [ ] Every profile file 52 front end reads or writes, owned by exactly one implementation: `sessionstore.js` and backups, `xulstore.json`, `extensions.json`, `addons.json`, `search.json.mozlz4`, `logins.json`, `key3.db`, `cert8.db`, `places.sqlite`, `favicons.sqlite`, `formhistory.sqlite`, `content-prefs.sqlite`, `permissions.sqlite`, `cookies.sqlite`, `handlers.json`, `containers.json`, `prefs.js`, `times.json`.
- [ ] Import from a **copy** of a real 52 profile. No downgrade of 153 profiles in place.

## Phase 14: verification and release gates

- [ ] Verbatim gate (`G:/Source/work` verifier): every front-end file from the phase 0 inventory matches the donor, or appears in the reviewed changed-lines list (native widget files only). Zero extra files in donor directories except build glue.
- [ ] Packaging gate (`G:/Source/work` packaging audit): every donor chrome URL and contract served by the donor file.
- [ ] First-run comparison with stock 52.9 ESR on fresh profiles: window layout, menus, context menus, panels, toolbar defaults, bookmarks, search engines, Add-ons Manager contents (theme list included), About dialog, preferences panes, about: pages, error pages.
- [ ] Visual comparison: widget reference set, text reference set, main window, every dialog listed above, on 96/120/144 DPI.
- [ ] Behavior tests: the donor's own browser-chrome, mochitest-chrome and xpcshell tests for each imported directory, run on this build.
- [ ] Security review: chrome privileges never reach content, Xrays on chrome-to-content access, the host sandbox intact, and every relaxation in the exceptions list justified.

## Exceptions (52 behavior not kept)

Each line: what, why, what replaces it.

- Startup category entries without the `service,` prefix are created with `getService` (153), where 52's app-startup notifier used `createInstance`. 153 components registered for `app-startup` are singletons that a second instance would duplicate; donor entries that rely on a fresh instance per notification have not been found. Entries with `service,` behave as in 52.
- Legacy generators, conditional catch and array comprehensions are accepted only in system-principal realms; 52 also accepted them in web content. Web pages written for 52 that used them get a syntax error.
- Legacy generator functions are not constructors; 52 let `new` run them. 153's generator frames cannot be constructing frames, and no donor code calls `new` on one. `new` throws "is not a constructor".
- Wasm GC objects (which 52 lacked) print `[object Object]` from `Object.prototype.toString` as the spec requires, not their class name.
- An expression closure cannot be a legacy generator (`function () yield 1` is a syntax error); 153 assumes generator bodies are statement lists. Written with braces it works.
- Members of a restored interface whose 153 version only added `[optional]` trailing parameters (same C++ signature) keep one JS name, and the object's class info lists `nsIFoo153` first, so `Services.obs.addObserver(o, topic)` and `notifyObservers(subject, topic)` work without the last argument where 52 threw "Not enough arguments". 52 callers always pass every argument; the 153 front end's ~2200 calls rely on the optional form.
- Wrappers for the restored 52 `nsISimpleEnumerator`, `nsIStringEnumerator` and `nsIUTF8StringEnumerator` get `Symbol.iterator` from their `…153` twin, so `for...of` works on enumerators returned through 52-typed members; 52 enumerators were not iterable. `entries()` stays on the `153` interfaces.
- 52 interfaces with `[notxpcom]` or `[nostdcall]` members (`nsIVariant`, `nsIWritableVariant`, the object streams) cannot be implemented in JS: the typelib marks them `builtinclass`. 52 let JS implement them, but a native caller of such a member would have crashed on the wrong calling convention.
