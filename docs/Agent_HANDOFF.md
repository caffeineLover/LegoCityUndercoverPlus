# Extended Fast Travel Engineering Handoff

Updated December 19, 2026. Continue the unfinished Extended Fast Travel
implementation on `main` for LEGO City Undercover executable version
`1.0.0.15609011`.

The city-map user interface is working: eligible Vehicle Call-In Points,
helipads, and Disguise Booths display the native `Travel to here?` panel and the
configured accept-control glyph. The city-context transition has been proven by
hand at the Downtown Disguise Booth: it preserves `Lego_City`, moves Chase,
waits for native spatial readiness, repeats placement, and restores the sky,
camera, city map, controls, lock, override, and fade. The implementation now
queues that same transition for all 46 approved destinations using an immutable
catalog of transforms composed from shipped placement and builder resources.
Those newly generalized arrivals still need hand validation.

## Repository state

- Repository: `E:\home\Code\LegoCityUndercoverPlus\LegoCityUndercoverPlus`
- Branch: `main`; there should be no development branches.
- Current commit: `ac432bb Add extended fast travel map prototype`
- The Extended Fast Travel work after that commit is intentionally uncommitted.
- Modified implementation files include `src/game/ExtendedFastTravelHooks.cpp`,
  `src/game/ExtendedFastTravelState.h`,
  `src/game/ExtendedFastTravelState.cpp`,
  `src/tests/ExtendedFastTravelStateTests.cpp`, and
  `src/tests/ExtendedFastTravelNativeTests.cpp`. The two Extended Fast Travel
  documents are also modified.
- `AGENTS.md` is user-owned and modified. Read and follow it, but do not edit,
  restore, stage, or commit it.
- Do not commit, push, tag, or release until the feature works in game and the
  user explicitly requests those operations.

The current local and deployed DLL contains the functional map hooks, the
single-flight city-context transition, destructor-guarded city-area readiness,
and authored arrivals for all 20 Vehicle Call-In Points, 9 helipads, and 17
Disguise Booths. Source and destination SHA-256 are both:

```text
7BE9C464B3B051CDC3735547DF54EEB8F14B54FB009512191C94DE6BD2A3F082
```

The final dispatcher retains only a pointer into the process-lifetime constexpr
catalog; it does not retain map-controller, UI-pin, locator, or streaming-world
pointers. The transition deliberately preserves the persistent `Lego_City`
context and uses the character's authored destination position to stimulate
ordinary spatial streaming. Do not return to the rejected approaches that
promote a district tile as the active world or send it through the full-level
transition controller; those caused the black sky, fixed camera, unusable map,
or perpetual jumping states documented below.

The seventh hook's observed ABI is:

```cpp
void __fastcall JobSystemManagerLoad(void* jobSystem,
	void* resourceObject);
```

The diagnostic logged live argument vtable RVA `0xC3D6C8`; RTTI identifies that
type as `LegoCityLevelContainer`. It remains temporary and must be removed with
the other diagnostic logging before release. Continue the outer request trace
statically unless a future live target first has a proven ABI, call frequency,
thread, lifetime, and inert-image trampoline.

## Assessment of the Codex and Copilot approaches

The two approaches are complementary rather than competing implementations.
The committed `ac432bb` snapshot represents only the first Codex prototype; it
does not represent all later Codex work. The six-hook native UI path, runtime
diagnostics, and lessons below were developed incrementally after that commit.
Do not use the commit boundary as an agent-performance boundary.

The agreed technical assessment is:

- The Codex transition-controller architecture is the stronger completion
  plan. Authored locators, destination plus neighbor streaming, finite timeout,
  single-flight state, cleanup on every exit, cooperative placement, and
  deterministic tests are required regardless of how native objects are
  obtained.
- The Copilot ScriptJob ownership trace was the better immediate trail for
  proving why fabricated `WorldLevel` and `Locator` wrappers were unsafe. It
  moved the investigation upstream to a native owner instead of borrowing an
  unrelated live value.
- Subsequent static work found a stronger primary acquisition route: the
  game's loader-owned level-definition table and manager-owned
  `StreamingLevel` construction path. The hybrid now has the best chance of
  success by placing that native manager route behind the Codex transition
  controller. ScriptJob ownership remains the fallback if the manager route's
  thread, request, or cleanup contract cannot be completed safely.

A direct hook at RVA `0x0E62C0` must not be repeated. Future diagnostics must
be static-first and become live only after the target's ABI, call frequency,
thread context, trampoline behavior, and object lifetime are proven.

### Comparison with the committed prototype

The committed `ac432bb Add extended fast travel map prototype` was Codex's
minimal initial implementation. The uncommitted post-`ac432bb` working-tree
changes are also Codex's work. Those changes expanded the prototype from two
hooks to the six-hook native UI path. The working tree additionally contains
the temporary seventh JobSystem diagnostic described above.

Copilot did not implement the four additional UI hooks. Copilot inherited that
six-hook functional path and contributed static tracing, failed narrow
diagnostics, diagnostic restoration, and handoff documentation.

### What Codex proved

- The selected pin's localization-description identifier can be temporarily
  substituted with the native train-description identifier so the normal
  `FASTTRAVEL_HERE` panel renders.
- The native `FastTravelSelected` dispatcher can carry an arbitrary stable
  destination string.
- The extension can preserve native train/ferry dispatch by forwarding names
  that are not in the exact 46-entry catalog.
- A two-hook implementation can preserve the existing map prompt boundary
  without writing coordinates or synthesizing challenge/reward state.

Codex's prototype was deliberately small: it hooked the information panel and
the final dispatcher. It did not yet establish how to create the native accept
action or how to make a custom pin reach the final dispatcher with the exact
catalog name.

### What Codex's post-prototype work added

The post-`ac432bb` work added four more hooks and proved the complete native
UI/confirmation path:

- `0x227F50` identifies the map-selection event and applies the three action
  bytes consumed by the native publisher.
- `0x2592B0` identifies the selected presentation category and substitutes the
  existing `FastTravelTrain` presentation row for an eligible custom pin.
- `0x25B160` is observed as the downstream confirmation presentation routine.
- `0x227AE0` begins native fast travel after the map closes.
- `0x229900` remains the final dispatcher.

This work also proved that byte `0x1C` is the decisive action gate.
Setting only bytes `0x1D` and `0x1E` cannot create the accept action because the
publisher tests `0x1C` first. The current detour calls the original map handler,
then applies `0x1C`, `0x1D`, and `0x1E` synchronously so the publisher consumes
the completed payload.

It also proved that the ordinary `MapPins.txt` reference
string is empty for custom pins. A scoped RAII override borrows the validated
`pinName` length and pointer for the synchronous activation read, then restores
both fields. This supplies the exact catalog name without changing persistent
map data or string ownership.

### What both agents learned

Both approaches must preserve the native UI and safety gates. Both deliberately
avoid coordinate writes and challenge/reward mutation. Both forward the exact
catalog name through the native event boundary.

Live testing proved that the arbitrary-name event path is not a generic travel
API. The map closes and the final dispatcher completes, but a custom
`DisguiseBooth_NY_DT_2025` name has no active subscriber that performs
streaming or movement. Codex's static assumption that the event was
arbitrary-name capable was therefore only half the answer. It proved event
construction, not transport.

### What did not work

- Do not assume that the arbitrary `FastTravelSelected` event performs travel.
- Do not pass the map-pin runtime interface to an entity/world transition.
  The interface has vtable RVA `0xC7E8C8`; its `+0x20` method is the no-op
  function at RVA `0x211520`. Passing it to an entity query crashed the game.
- Do not write map-pin coordinates or invent a fixed offset.
- Do not retain an arbitrary native world search root as a durable
  `WorldLevel` resolver. A null-root lookup failed, and two observed legitimate
  roots did not resolve `NY_Downtown_2025`.
- Do not add a temporary hook at `0x0E62C0` as a read-only diagnostic. That
  hook caused all map locations to disappear. The hook was removed and the
  clean production DLL restored the map.
- The failed `0x0E62C0` diagnostic also logged a noncanonical job vtable and an
  implausible job index. Those values were not a valid proof of the wrapper,
  job, or context layouts; they demonstrated only that the guessed offsets
  were wrong. Do not use those logged values as ABI evidence.
- Do not call ScriptJob RVAs directly from a fabricated wrapper. The nested
  ownership is now proven, and it specifically requires a manager-deserialized
  descriptor and native outer job-resource request that fabricated fields do
  not provide.

### Lessons for the next agent

1. Keep the working native UI integration. It is the proven player-facing
   boundary.
2. Treat the final event dispatcher as a UI completion boundary, not a
   transport service.
3. Do not try to fix the missing movement by modifying the event or adding
   another direct pointer/coordinate write.
4. Prefer a native manager API or a complete native job/context owner over
   borrowing an unrelated live world search root or script value.
5. A one-shot read-only diagnostic is acceptable only if it does not hook a
   high-frequency or layout-sensitive native routine. The failed `0x0E62C0`
   hook proves that even a read-only post-call inspection can change behavior
   if the hook target is not safe for MinHook or the call chain is sensitive.
6. Before a new diagnostic hook, prove the target's call frequency, ABI,
   thread context, and the effect of the trampoline. Prefer static tracing and
   a native-image trampoline test before live deployment.
7. Record the exact clean DLL hash and restore the production hook set after
   every failed diagnostic.

### Recommended reverse-engineering path

Continue from the native `JobSystem` request path that supplies a serialized
job resource, not from the temporary `0x0E62C0` hook.

The corrected static trace establishes the following native types through
MSVC RTTI, rather than inferred field names:

- vtable RVA `0xC49038` is `ScriptJobComponent::Manager`;
- vtable RVA `0xC490A8` is `ScriptJobComponent`;
- vtable RVA `0xC49010` is `JobScriptContext`;
- vtable RVA `0xD155A8` is the base `ScriptContext` type;
- vtable RVA `0xC47668` is `JobManager`; and
- vtable RVA `0xC47728` is `JobSystem`.

This corrects two earlier interpretations. RVA `0x0E3AC0` does not allocate a
standalone ScriptJob from a context. It is the virtual factory at manager slot
`+0x38`; it allocates a 0x58-byte `ScriptJobComponent` and passes the real
`ScriptJobComponent::Manager` plus the serialized component index to the base
constructor. RVA `0x0E3D20` does not create the job's owning wrapper. It is a
`JobScriptContext` virtual that allocates a 0xC8-byte base `ScriptContext` and
calls RVA `0x653090` with the `JobScriptContext` as its parent.

The proven owner chain is:

```text
global JobSystem* at RVA 0x17ECA08
  -> JobSystem virtual +0x118 (RVA 0x0DD950)
     allocates and loads a 0x6D0-byte JobManager
  -> JobManager embeds ScriptJobComponent::Manager at +0x308
  -> the manager deserializes its component and descriptor arrays
  -> each ScriptJobComponent references that manager and one owned descriptor
  -> a running component owns one JobScriptContext at component +0x38
  -> the JobScriptContext points back to its component at context +0xC8
```

The descriptor is especially important. During deserialization, the component
temporarily contains a 16-bit descriptor index at `+0x40`. Manager virtual
slot `+0x58` (RVA `0x0E5D20`) allocates a 24-byte-per-entry descriptor array at
manager `+0x1D0`, then replaces each component's index with a pointer into that
manager-owned array. The descriptor carries a 16-bit reference count at
`+0x10` and a loaded byte at `+0x12`. A path pointer alone is therefore not a
valid substitute for this object.

The component lifecycle is also statically proven:

- virtual `+0x28`, RVA `0x0E62C0`, acquires the manager-owned descriptor,
  schedules loading through `0x0E6110` if necessary, then creates the context;
- RVA `0x0E3B70` builds the normalized script path, resolves it through
  `0x654CC0`, allocates a 0xD0-byte `JobScriptContext` through `0x653160`, and
  stores the component back-pointer at context `+0xC8`;
- virtual `+0x38`, RVA `0x0E6020`, advances the context and invokes the script's
  `JobStart` entry point;
- virtual `+0x30`, RVA `0x0E63B0`, invokes `JobStop` when available, destroys
  the context, decrements the descriptor reference, and unloads the descriptor
  through `0x0E6180` when the last reference is released;
- the component destructor at `0x0E3650` also destroys a remaining context and
  its parameter bindings; and
- the `JobManager` destructor at `0x0DD690` destroys its embedded component
  manager through `0x0E34A0`, which releases the descriptor resources and
  arrays.

The generic state machine at RVA `0x0E3050` calls these virtual start, stop,
update, and completion slots according to the component state at `+0x2C`.
Hooking `0x0E62C0` therefore intercepted a shared lifecycle boundary used by
every ScriptJob component; it was not a fast-travel-specific start call. That
is consistent with the observed disappearance of map locations when the hook
was installed.

The remaining blocker is no longer basic object ownership. It is obtaining a
valid serialized job resource and letting `JobSystem`/`JobManager` perform the
native manager load at RVA `0x0DE6D0`. It remains unproven whether the game can
load a mod-supplied loose job/script resource, how an isolated job is named and
requested, which game thread owns the request, and how its completion is
reported to the requester. Do not construct the component, descriptor, or
context independently: doing so would bypass the now-proven manager ownership
and cleanup contract.

The shipped city job data makes this constraint concrete. GAME7 contains
`jobs/lcu.lego_city.jobleveltree` and `jobs/lcu.jobdatamap`. The first file was
decoded read-only as a `JobE 0.2 JobTree` resource containing:

- 1,518 named job nodes;
- 1,136 serialized `Script` component records; and
- a 550-entry script-path table.

Each `Script` component record identifies its owning job-node ordinal, its
script-table ordinal, and zero or more name/value parameters. For example,
component `0x0137` belongs to
`City_Setup.General.Tile_PigCannons.NY_Downtown_1925.Pig_Control`, uses script
descriptor `0x0027`, and supplies `wlTileName=NY_Downtown_2025`. This proves
that the world identifier is valid authored data. The failed null/arbitrary
context lookups were context-ownership failures, not a spelling or naming
failure.

The same table maps descriptor `0x002F` to
`City_Setup\General\Train_Setup\TeleportPlayer.sf`, `0x003D` to the ferry
spawn script, `0x003F` to the helicopter-hotspot script, `0x0224` to the Super
Build save registrar, and `0x0225` to the Disguise Booth save registrar. Save
leaves such as `DisguiseBooth_Saves.NY_Downtown.2025` and
`SuperBuild_Saves.NY_Downtown.1924_VD` deliberately have no Script component;
their parent registrar owns the code while the leaves supply persistent data.
Consequently, a script path by itself cannot stand in for a serialized
component and its manager-owned descriptor.

If the resource/request path cannot be proven statically, stop pursuing
ScriptJob construction and investigate the manager-level world streaming
request/release API instead. Do not choose a mechanism merely because it is
shorter.

### New static and runtime evidence

The outer trace has now established the following:

- Runtime reading of the global JobSystem pointer confirms that it has vtable
  RVA `0xC47728`, matching the static `JobSystem` RTTI identity.
- `0x0DD950` is JobSystem virtual slot `+0x118`. It allocates a 0x6D0-byte
  `JobManager`, constructs it through `0x0DD440`, then calls `0x0DE6D0`.
- `0x0DE090` is only called by `0x0DE6D0`. It validates a resource object and
  derives the `.%s.jobleveltree` resource path from the loader-owned argument.
  The function loads the pointer at argument `+0x30`, skips its one-byte prefix,
  and passes the remainder as the `%s` value. That narrow layout must not be
  generalized to unrelated registry object types.
- A read-only enumeration of the live JobSystem resource registry found 662
  top-level entries. It did not identify a valid job resource or prove the
  resource-object layout needed by `0x0DD950`.
- A live registry resource object with vtable RVA `0xC46B38` was examined.
  Its `+0x30` field points to another resource object, not a character string.
  Therefore the earlier assumption that every registry resource's `+0x30`
  field is a path/name pointer is wrong.
- The resource object passed to `0x0DD950` must be identified from the actual
  caller or from a known serialized job resource. Do not infer it from the
  generic registry object with vtable `0xC46B38`.
- The bounded live hook has now observed the actual argument twice. Both
  instances used vtable RVA `0xC3D6C8`, whose RTTI name is
  `LegoCityLevelContainer`. The logged `+0x30` values were pointers rather than
  inline strings, consistent with `0x0DE090` following that field before
  skipping the one-byte path prefix.

The `0x0DD950` hook distinguishes these object types during a live JobManager
load. It remains a temporary one-shot diagnostic in the current working tree
and deployed DLL; remove it before release. It is not proof of object ownership
or a request API. Until the resource owner and request lifecycle are
identified, no direct call or fabricated field write is approved.

## Agreed hybrid implementation plan

Treat each stage as an evidence gate. Do not begin a later stage merely because
an address or plausible object field has been found.

### Stage 1 Preserve the verified UI baseline

- Keep the six functional UI and confirmation hooks unchanged. The seventh
  JobSystem hook is diagnostic-only and must never become a transport
  dependency.
- Keep trains and ferries on their original native paths.
- Do not reintroduce the `0x606B80` context probe or the `0x0E62C0` ScriptJob
  hook.
- Preserve the deployed DLL hash so a failed diagnostic can be removed and the
  known-good map behavior restored immediately.

### Stage 2 Prove the complete ScriptJob request statically

The inner owner has been traced from `0x0E3B70`, `0x654CC0`, `0x653160`,
`0x0E3AC0`, and `0x0E3D20` through `ScriptJobComponent::Manager`, `JobManager`,
and the global `JobSystem`. Continue outward from `JobSystem` virtual `+0x118`
and `JobManager` load RVA `0x0DE6D0` to the legitimate serialized resource
request and its completion owner. Establish all of the following before any
live hook or direct call:

- Exact Win64 signatures and required object layouts
- Constructor, reference-count, stop, completion, and destructor paths
- Which object owns the context and how long that context remains valid
- The thread on which creation, update, completion, and destruction occur
- How the script path is found, loaded, parsed, and rejected
- Whether loose or mod-supplied `.sf` files can be loaded, or whether only
  packed shipped scripts are available
- How job parameters and completion status are supplied and observed
- How `WorldLevel` and `Locator` wrappers are destroyed with the job

The success criterion is a complete lifecycle diagram backed by disassembly,
including the cleanup caller. A constructor address without its owner and
destructor is not sufficient.

Current Stage 2 status: the type identities, embedded-manager ownership,
descriptor ownership, component/context construction, state-machine calls,
the nested destructor chain, and the shipped serialized job-tree structure are
proven and recorded above. The open portion of this gate is the outer request
lifecycle: the legitimate loader-owned resource object, its request thread,
request ownership, and completion notification. Until those are proven, Stage
3 must not begin.

### Stage 3 Validate the chosen boundary without gameplay mutation

Only after Stage 2 succeeds, verify that MinHook can decode the proposed
boundary against an inert mapping of executable `1.0.0.15609011`. Then deploy a
bounded read-only diagnostic that uses a genuine native owner and records only:

- The exact script path and successfully created job/context types
- Resolution of `NY_Downtown_2025`
- Resolution of the placed Downtown booth exit locator
- The corresponding vtable/name evidence and normal completion/cleanup

This prototype must not set force-load bits, fade the screen, disable controls,
or move a player. If map behavior, input, or native object state changes, remove
the diagnostic and return to static analysis.

### Stage 4 Implement the deterministic transition controller

Put policy and time-dependent behavior in a testable state module, separate
from native hooks and wrappers. It must provide:

- Single-flight admission and re-entry rejection
- Explicit origin, destination, and ownership state
- Finite loading and locator-resolution timeouts
- Cancellation before movement with complete origin-side cleanup
- Destination-side cleanup after movement has begun
- Separate player-one and player-two placement
- Idempotent restoration of load requests, AI overrides, controls, locks, and
  fade state

The controller calls a narrow native adapter. It must not know native offsets,
vtable layouts, or script-wrapper ownership details.

### Stage 5 Complete one Disguise Booth transition

Use `DisguiseBooth_NY_DT_2025` as the first end-to-end destination. Mirror the
shipped train teleport script's behavior:

1. Acquire the exact destination and adjacent levels through the proven owner.
2. Resolve the authored `iDisguiseBooth_CMPLX.DisguiseBooth_out` locator.
3. Fade out and request owned loads.
4. Poll readiness without blocking the game thread.
5. Place players on foot, settle collision, and perform the verified second
   placement pass.
6. Restore controls and fade, then release only the loads owned by this
   transition.

Test same-tile and cross-city travel, vehicles, ridden objects, two-player mode,
timeout, cancellation, and focus loss before adding other destination types.

### Stage 6 Expand only from explicit metadata

Add exact world level, adjacent level, placed instance, safe locator, and
player-two placement metadata to the 46-entry catalog. Do not derive special
world names from pin prefixes at runtime. Validate every Vehicle Call-In Point
and helipad individually because their authored walking-safe locator is still
unproven.

### Fallback decision

Abandon the ScriptJob route if any required owner, destruction path, completion
signal, or script-loading mechanism remains speculative after static tracing.
Continue with the manager route only after identifying a balanced native
request/release pair and a legitimate locator resolver. The transition
controller, destination metadata, validation plan, and UI hooks remain the same
under either adapter.

## Required workflow and constraints

Use the lightweight workflow requested by the owner:

1. Reverse-engineer ABI, ownership, and hook lifetime before making native
   calls or writes.
2. Test one explicit hypothesis at a time with the smallest safe diagnostic.
3. Build and run focused tests during development. Run the full suite only at a
   meaningful milestone.
4. Deploy every build the owner is expected to test, while the game is stopped,
   and verify matching source and destination SHA-256 hashes.
5. Keep durable technical discoveries in documentation. Remove temporary noisy
   diagnostics once the behavior is understood.
6. Add code comments only where they teach a competent programmer something
   useful about the game ABI, ownership, safety boundary, or non-obvious logic.

Use tabs, Allman braces, and the existing C++ naming style. Preserve the Win64
ABI exactly. Avoid speculative memory writes. Generated `Release/` and `Debug/`
files must not be committed.

## Approved feature behavior

Extended Fast Travel covers exactly these constructed or activated map pins:

- 20 Vehicle Call-In Points
- 9 helipads
- 17 Disguise Booths

Native trains and ferries must remain untouched. Ferry booths already support
native fast travel. The extension must continue to require:

- `ExtendedFastTravel=true`
- The destination-family option enabled
- The exact destination name in the 46-entry catalog
- Super Fast Travel unlocked and active
- The native `FastTravelLock` clear
- No active City Side Mission, including Free Runs and vehicle time trials

Players must arrive safely on foot. A complete implementation must support both
players or fail closed when safe cooperative placement is unavailable. It must
not award, complete, or otherwise alter challenge state.

## What currently works

The functional implementation in `ExtendedFastTravelHooks.cpp` owns six map
hooks:

| RVA | Purpose |
| --- | --- |
| `0x25AAF0` | Populate the map information panel |
| `0x227F50` | Handle map selection and activation events |
| `0x2592B0` | Select the map-pin presentation row |
| `0x25B160` | Show the fast-travel presentation |
| `0x227AE0` | Begin native fast travel after the map closes |
| `0x229900` | Dispatch `FastTravelSelected` |

Those six hooks establish a successful native UI path. The current working
tree also owns the temporary read-only `0x0DD950` JobSystem diagnostic described
above; it does not participate in UI or transport.

1. RVA `0x25AAF0` temporarily substitutes the native train description ID so
   the normal `FASTTRAVEL_HERE` text is rendered.
2. The map selection event descriptor is at RVA `0x183FA28`. Its payload has
   the pin node at `+0x10`, action mode at `+0x18`, and action bytes at `+0x1C`,
   `+0x1D`, and `+0x1E`.
3. The extension calls the original map handler first, then sets `+0x1C` to mark
   the action available, `+0x1D` to expose fast travel, and `+0x1E` according to
   the native selection phase. Setting only `+0x1D` and `+0x1E` cannot create
   the accept action because publisher RVA `0x258990` tests `+0x1C` first.
4. RVA `0x2592B0` normally returns the selected pin category's presentation.
   Vehicle, helipad, and booth rows have no accept binding. The detour returns
   the existing `FastTravelTrain` row, identified by category hash
   `0xB2117D0B`, only for a fully eligible extended pin.
5. Activation descriptor RVA `0x183FAC8` carries the outer map node. Its `+0x20`
   field points to the `MapPins.txt` record.
6. Ordinary extended pins have an empty `reference` string. A scoped RAII
   override lends the validated `pinName` length and pointer to that synchronous
   native read, then restores both fields. The controller therefore receives
   the exact catalog name without changing string ownership or persistent map
   data.
7. The custom name reaches RVAs `0x227AE0` and `0x229900`. The native
   `FastTravelSelected` event has no active subscriber for these custom names,
   so dispatch completes without movement.

The Z glyph and confirmation panel have been repeatedly verified in game for a
Vehicle Call-In Point and `DisguiseBooth_NY_DT_2025`.

## Verified map and string layouts

The `MapPins.txt` record is `0x70` bytes. Relevant fields are:

| Offset | Meaning |
| --- | --- |
| `+0x00` | Optional native `reference` string |
| `+0x28` | Localization description ID |
| `+0x30` | Native `pinName` string |

The native strings used here store a 16-bit byte count at string offset `+0x02`
and the data pointer at `+0x08`.

The map controller stores the selected destination name at:

| Offset | Meaning |
| --- | --- |
| `+0x2AA` | Stored length |
| `+0x2B0` | Data pointer |
| `+0x2B8` | 64-byte inline buffer |

Some native paths count the null terminator and others do not. The current
reader accepts both representations and fails closed on zero, null, or more
than 64 bytes.

## Failed approaches and lessons learned

### The final event is not arbitrary native travel

Although RVA `0x229900` can carry an arbitrary destination string, live testing
proved that no subscriber handles the extended pin names. Treat the event as a
UI completion boundary, not a generic travel API.

### The direct native branch is entity-only

RVA `0x227AE0` resolves native fast-travel references through RVA `0x8A4180`.
When that succeeds it can call RVA `0x229140`, whose observed ABI is:

```cpp
void __fastcall DirectFastTravel(MapController* controller,
	bool onePlayerOnly, void* explicitDestinationEntity);
```

The explicit destination is passed to the generic transition at RVA `0x8A5280`.
That path reads a full world-entity layout, including a name near `+0x58` and
fields hundreds of bytes into the object. It is not safe for map-pin adapters.

The object linked from the resolved map pin is a map-pin runtime interface with
vtable RVA `0xC7E8C8`; its `+0x20` method is the no-op function at RVA
`0x211520`. Passing it to an entity query caused the game to crash on the third
confirmation. That prototype was removed immediately. Never call entity,
world, locator, or transition functions with this map-pin object.

### Map coordinates are not safe arrivals

The pin or placed builder position can be centered inside an object, above a
roof, next to a roof edge, or on a vehicle spawn pad. Do not write the player to
map coordinates or add an invented fixed offset. Use an authored locator and
validate collision-safe placement for every destination.

### Null-root `WorldLevel` lookup is insufficient

RVA `0x606BE0` returns the global world-level manager. Resolver RVA `0x606B80`
has the observed ABI:

```cpp
void* __fastcall ResolveWorldLevel(void* manager,
	const char* name, void* searchRootWorld);
```

It first searches the manager's instantiated-level collection through RVA
`0x60CBB0`. If that fails and `searchRootWorld` is non-null, it enumerates that
world hierarchy through RVA `0x60CCD0`. A null-root lookup for
`NY_Downtown_2025` returned null in game.

The removed diagnostic hooked `0x606B80`, observed two unique legitimate native
search roots supplied by existing game callers, and performed a bounded
read-only lookup after each native call. At 4:11 PM on December 17, 2026 the
test logged:

```text
none of 2 observed native search roots resolved NY_Downtown_2025
```

This disproves the assumption that any convenient current world exposes all
city-tile definitions. Do not retain either observed root, fabricate a root,
or turn this diagnostic into a production dependency. The earlier handoff
called these values `ScriptContext` pointers; disassembly of `0x606B80` and its
native callers corrects that label.

### `WorldLevel` script wrappers do not own native levels

The `WorldLevel` script type is registered near RVA `0x65A7F0`. Its wrapper is
only `0x28` bytes, uses script type code `0x0F`, and stores the native
`WorldLevel*` at wrapper offset `+0x20`. RVA `0x65A120` constructs a wrapper
around a supplied native pointer and attaches the wrapper to the current script
owner; it does not create, retain, or request the native world itself.

The name-based script constructor at RVA `0x65A270` obtains its current world
search root through the script owner chain before calling the global manager at
RVA `0x606BE0` and resolver RVA `0x606B80`. This is why reproducing only the
wrapper layout cannot make a missing city tile available: the wrapper is a VM
value around a raw pointer returned by an existing native owner.

The manager-side lookup is now bounded more precisely:

- RVA `0x60CBB0` enumerates the manager's instantiated-level collection and
  compares the requested name with the native object's name at `+0x68`.
- On a miss, RVA `0x60CCD0` can enumerate levels exposed by the supplied world
  search root.
- Neither routine creates a level or starts an asynchronous load.

`WorldLevel.ForceLoad` and `WorldLevel.Enable` remain evidence about the
downstream streaming contract, not approved entry points. In particular, a
hand-built wrapper would add no native lifetime or load ownership.

### Scoped `Locator` resolution is understood after world acquisition

The `Locator` script type string is at RVA `0xC6B6D8` and its registration is
near RVA `0x5B3C40`. The concrete `AILocatorScriptVariable` allocation is
`0x60` bytes. The scoped constructor at RVA `0x5B3440` copies a
`(WorldLevel*, locatorName)` pair into the wrapper and establishes these
evidence-backed fields:

```text
+0x38  owned locator-name value
+0x40  native WorldLevel pointer
+0x48  resolved locator reference
```

After validating the supplied world, the constructor calls resolver RVA
`0x5B3EA0`. That resolver reads the native world at `+0x40`, follows the
world's locator-root field at `+0x98`, obtains the search root through RVA
`0x0008860`, resolves the authored name through RVA `0x58A6F0`, and assigns
the result to wrapper `+0x48` through the native reference-assignment routine
at RVA `0x0C5500`.

The resolved native locator's authored transform is now evidence-backed:
floats `+0x88`, `+0x8C`, and `+0x90` are its position, and `+0x94` is its
direction. Multiple native consumers copy those fields; the
`Locator.GetDirection` action at RVA `0x5B3F40` independently reads `+0x94`.
Use the layout only for a synchronous read after RVA `0x58A6F0` succeeds.

This changes the immediate blocker: a scoped locator does not need another
arbitrary search root once a legitimate native destination `WorldLevel*`
has been acquired and kept alive. The remaining hard problem is the native
world request/release owner, its asynchronous completion, and its thread and
lifetime rules. Do not fabricate either wrapper; use these layouts only to
recognize and validate genuine native values until that owner is proven.

### Loader-owned level definitions provide a native acquisition route

The game keeps authored level definitions in a global table. The table pointer
is at RVA `0x1C7EB80`, its count is at RVA `0x1C7EB6C`, each record is `0x188`
bytes, its level name is at `+0x70`, and its manager-owned native
`StreamingLevel*` cache is at `+0xB0`. RVA `0x805A00` is the native linear name
lookup over this table and returns the matching record index or `-1`.

The table's startup provenance is now static evidence rather than inference.
At RVA `0xA33207`, the game passes the literal `levels\\levels.txt` to parser
RVA `0x805FE0`; `edx = 0x4B0` supplies the table's maximum record capacity and
`r8 = &count` supplies RVA `0x1C7EB6C`. RVA `0xA33213` stores the returned table
pointer at `0x1C7EB80`, then initialization continues through RVA `0xA00AD0`.
A full-text disassembly search found that as the only direct store to the table
pointer and found no direct clear. This strongly supports a process-wide
authoritative definition array, but it does not by itself prove that every
pointer inside each record remains stable during world-manager resets.

Runtime reset code reinforces that distinction. RVA `0x7B34C0` walks every
definition without replacing the global array. It can repair or release the
record's `+0xC8` auxiliary reference and calls RVA `0x7EDF70` for per-definition
bookkeeping. It does not clear the table pointer. The cached `StreamingLevel*`
at `+0xB0` must therefore still be treated as a borrowed, manager-owned value:
read it only at the transition boundary and never retain it across frames
without a proven manager reference/request contract. Formal process-shutdown
deallocation of the array has not yet been located.

RVA `0x803C60` is the corresponding ensure operation. It first asks the global
world manager for the definition's exact name. On a miss, it can allocate a
`0x2D0`-byte object, call constructor RVA `0x60A2B0`, link the new object into
the manager through RVA `0x606210`, and cache it in definition `+0xB0`. RTTI
identifies the constructed type as `StreamingLevel` through vtable RVA
`0xD0B050`. Its resource path is built as `levels\\%s` from the authored
definition fields; it is not guessed from the map-pin name.

There are only two direct callers:

- RVA `0x807930` runs during definition setup with the force argument false.
- RVA `0x807E3C` runs from the game's own full-transition retry with the force
  argument true, then retries transition routine RVA `0x7F25B0`.

With force false, definition flag bit `+0x17A & 1` can leave a level lazy and
uninstantiated. That explains why the earlier null-root manager lookup could
fail even though `NY_Downtown_2025` is valid authored data. With force true,
the native transition path deliberately instantiates such a definition.

This is the most promising primary acquisition boundary. It avoids fabricating
VM wrappers and reuses both the loader's authored metadata and manager-owned
native object. It is not yet approved for a mod call: prove the calling thread,
definition-table readiness, behavior during shutdown/reload, and the correct
release policy first. The definition record's destructor does not delete the
cached `StreamingLevel`; the global world manager owns that lifecycle.

## Native streaming evidence

The shipped script
`jobs/scripts/city_setup/general/train_setup/teleportplayer.sf` provides the
best behavior reference. Its safe sequence is:

1. Choose a destination `WorldLevel`, an adjacent `WorldLevel`, and an authored
   arrival `Locator`.
2. Disable vehicle controls or enable character AI override.
3. Call `ForceLoad(true)` on both levels.
4. Fade out and wait one second.
5. Teleport once, lock the character or vehicle, and wait until both levels are
   fully loaded.
6. Unlock and teleport a second time to the same authored locator.
7. Restore AI and controls, fade in, and release both force-load requests.

The `WorldLevel.ForceLoad` script binding is at RVA `0x65A310`. After unwrapping
the script value, it toggles bit `0x02` in the byte at world object `+0x2C8`.
The `WorldLevel.Enable` binding begins at RVA `0x65A380` and calls RVA
`0x60E2E0`, which maintains additional state including a count at `+0xAA`.
RVA `0x60CDB0` walks a world node to its loadable leaf. These addresses are
useful evidence, but direct bit writes are not yet approved: ownership and
restoration must be understood so the mod cannot cancel another job's load.

RTTI for the script actions verifies the readiness predicates. The
`SAction_WorldLevel_IsLoaded` action calls RVA `0x60CDB0` and succeeds when the
resolved loadable leaf exists and bit `0x04` at leaf `+0x2C8` is clear. The
`SAction_WorldLevel_IsFullyLoaded` action additionally requires bit `0x08` to
be clear. These are safe candidates for a read-only poll after acquisition,
but the transition still needs a finite timeout and world-lifetime guarantee.

The custom transition should mirror the script's sequencing, finite readiness
wait, double placement, and cleanup. It should use verified native operations
instead of copying the script binding's raw field write without ownership.

The character placement chain is no longer opaque. RTTI identifies
`CharacterAction_Teleport`, whose execution method at RVA `0x114DD0`
ultimately calls position primitive RVA `0x6709F0` and optional facing update
RVA `0x66F720`. The script layer supplies a resolved native character and a
four-float position derived from its locator argument. Do not call these yet:
player lifetime, vehicle removal, collision settling, two-player placement,
and failure cleanup remain part of the ABI/lifecycle proof.

## Newly proven controller boundaries

### Stable main-thread update point

RVA `0x8E89E0` is the best current per-frame boundary for the transition state
machine. A full disassembly search found one direct call, at RVA `0x8E9DF9`,
inside the main world-controller update. The caller passes its controller in
`rcx`, the current world object in `rdx`, and `&controller->field_C4` in `r8`.
The callee preserves the world, runs normal world systems, calls Extras refresh
at RVA `0x7EFDD0`, and writes zero through the third argument. Use this ABI:

```cpp
using UpdateWorldSystems = void (__fastcall *)(void* controller,
	void* currentWorld, int* updateResult);
```

If this hook is added, validate the entry bytes and an inert-image MinHook
trampoline in `ExtendedFastTravelNativeTests` first. The detour must call its
original exactly once, then advance at most one bounded transition step. Never
poll streaming in a loop inside the callback.

### Player reacquisition

RVA `0x67A530` is a checked `GetActivePlayer(index)` wrapper over global player
array RVA `0x1C74920` and raw accessor RVA `0x6782C0`. It returns null unless
the slot's active state at `+0x320` and `+0x3E0` is valid. Native code uses it
for both player indices zero and one. RVA `0x66AAC0` returns slot `+0xAA8`; RVA
`0x7EF080` resolves the slot's live character chain and returns `+0xBB0` only
when its required `+0xB18` owner exists.

RVA `0x227AE0` independently reads the initiating index from map controller
`+0x328` and reacquires the same slot before beginning native travel. Preserve
that pattern: retain only the initiating index and catalog strings in custom
state. Reacquire both player slots and characters at every phase; never retain
these raw pointers across a frame or streaming transition.

### Balanced native travel lock

The global lock at RVA `0x183EA48` is a count. RVA `0x227630` initializes one
owner byte and optionally increments the count; RVA `0x228680` decrements only
if that same byte is still true. A controller-private byte can therefore own a
balanced lock, but `0x227630` must be called only once while that byte is false:
it unconditionally clears the byte before applying its requested initial value.
Release the byte through `0x228680` on success, timeout, cancellation, shutdown,
or any failed acquisition after the lock is taken.

### Native fade ownership

`FadeScreen` RTTI leads to execution method RVA `0x1078F0`; `IsScreenFaded`
uses RVA `0x1081B0`. The native fade manager pointer is at RVA `0x1C7FD48`.
The underlying calls are:

- `0x605770(manager, &stageSix, 0)` selects fade stage `6`;
- `0x605830(manager, ownerToken, 2)` increases opacity toward black;
- `0x605830(manager, ownerToken, 1)` decreases opacity toward clear;
- `0x6057D0(manager, 0.0f)` sets the clear starting opacity for fade-out;
- `0x6057D0(manager, 1.0f)` sets the black starting opacity for fade-in; and
- `0x6055A0(manager)` reads the current `0..1` fade amount.

Native helpers at RVAs `0x200E0` and `0x20140` confirm those exact mode/amount
pairs. The shipped train script supplies the semantic cross-check:
`FadeScreen(true, ...)` uses mode `2` from `0.0f` before teleporting, and
`FadeScreen(false)` uses mode `1` from `1.0f` afterward. Use a process-lifetime
static owner token for the custom transition, record whether this controller
initiated the fade, and clear only that owned fade during cleanup. Do not infer
fade ownership from the global amount.

### Same-thread streaming evidence

The loader ensure call now has a credible main-thread execution contract. The
same main world-controller path that calls the proposed update boundary at RVA
`0x8E9DF9` later calls RVA `0x807DD0` at RVA `0x8E9E7B`. RVA `0x807DD0` can call
the native level ensure operation at RVA `0x803C60` with its force argument set
to true. This proves that the game itself performs level ensure work on the
same update path proposed for the custom controller; it is substantially
stronger evidence than merely finding the function in unrelated setup code.

RVA `0x803C60` behaves as:

```cpp
void __fastcall EnsureStreamingLevel(LevelDefinition* definition, bool force);
```

It reads the definition name at `+0x70`, asks the global streaming manager for
an existing level, and may allocate, construct, register, and cache a native
`StreamingLevel` at definition offset `+0xB0`. The returned/cache pointer is
still manager-owned. Never retain it across a frame; reread the cache and
revalidate its vtable at every transition step.

The `WorldLevel.ForceLoad` binding at RVA `0x65A310` unwraps the native world
from its script wrapper at `+0x20` and directly toggles bit `0x02` in the
world's flags at `+0x2C8`. This is not a reference-counted request. A custom
transition may clear that bit only when it observed the bit clear and set it
itself, and only after confirming that the definition still caches the same
world. The native travel lock and free-roam policy gate reduce, but do not
eliminate, the risk of another system acquiring the same flag concurrently.

### Native control and vehicle evidence

The shipped train script's full order is now known. It disables vehicle
controls or enables character AI override, force-loads the destination and its
adjacent level, fades to black, performs one placement, acquires a placement
lock, waits for both levels to be fully loaded, waits another half second,
performs a second placement, restores controls, fades clear, then releases both
force-load requests. The custom controller should preserve the two placements
and balanced cleanup while using its safer rule of waiting for full load before
the first placement.

`Character_SetAiOverride` executes at RVA `0x114070`. It calls RVA `0x66F6C0`
with command `0x5C`, the requested enabled state, and an integer value of one;
when character field `+0x78` is present it also calls RVA `0x585260` with zero.
This is a feasible native control-ownership pair for on-foot players, provided
the character is reacquired and validated in the same frame as each call.

Vehicle handling is not yet safe. The character `GetVehicle` action executes
at RVA `0x112C80`; accessor RVA `0x0006D00` copies the managed vehicle reference
from character offsets `+0x428/+0x430` and increments its control block. The
`Character_ExitVehicle` action at RVA `0x1112F0` is not a simple function: it
constructs an event for the component at character `+0x340` and dispatches
through virtual method `+0x220`, with mode-dependent behavior. Do not call it
until its event ABI, reference ownership, and completion behavior are proven.
The first mutating prototype must therefore reject or cancel cleanly when any
active player is in a vehicle or riding another object.

### Deterministic controller status and required correction

An uncommitted deterministic state machine now exists in
`ExtendedFastTravelState.h/.cpp`. It enforces single-flight execution, a finite
default timeout, a settling interval, two placement commands, fade-in, and one
cleanup command. Focused tests cover success, timeout, cancellation, re-entry
rejection, and cleanup behavior. Native pointers deliberately remain outside
this module and must be reacquired by the hook layer every frame.

One state-model bug was found immediately before this handoff update and has
not yet been patched. `WaitingForClear` currently treats `!screenBlack` as a
fully clear screen. That becomes true as soon as opacity starts decreasing, so
cleanup could run at the beginning of fade-in. Add an independent
`screenClear` observation, keep `screenBlack` for the fully opaque placement
gate, and make `WaitingForClear` require `screenClear`. Update the success test
to set this new observation before expecting cleanup, then rerun the focused
state test.

The inert-image native test now validates the exact 16-byte prologue at RVA
`0x8E89E0`:

```text
48 8B C4 53 57 41 54 48 83 EC 50 48 89 70 18 4C
```

It also creates and enables an ABI-correct MinHook detour against the inert
game image. The test passed. The production DLL still contains only the seven
existing hooks; the main update hook has not yet been installed or deployed.

## Packed game-data evidence

A temporary, isolated build of `Divengerss/NTT-Dat-Exporter` was used to inspect
the shipped archives. Nothing from the extractor belongs in the repository.
The inspected exporter commit was
`2c3a7ca2f0a73ee53471df2a17fa44dd49b4215f`. Current temporary paths, if they
still exist, are:

```text
C:\Users\p\AppData\Local\Temp\lcup-dat-tools-1b2cc14288c64faab95c3ade331f5c43
  NTT-Dat-Exporter\
  TTDAT\dat_info.csv
  targeted-extract\
```

Useful authored evidence includes:

- GAME7 owns the city `jobleveltree` and `jobdatamap`; GAME4 owns the plaintext
  `.sf` scripts referenced by the serialized Script descriptors.
- `DisguiseBooth_Saves\RegisterSuperCounter.sf` explicitly pairs
  `DisguiseBooth_Saves.NY_Downtown.2025` with map pin
  `DisguiseBooth_NY_DT_2025`.
- `SuperBuild_Saves\RegisterSuperCounter.sf` is the authoritative pairing of
  completed Vehicle Call-In/helipad pin names with their save nodes. It also
  confirms the shipped lowercase `d` in `VDCar_NY_LCX_2103_Vehdrop`.
- The Disguise Booth builder has locator `DisguiseBooth_out` and the Downtown
  tile contains placed instance `iDisguiseBooth_CMPLX`.
- Vehicle Call-In and helipad builders contain `GizDropPoint`, but it is not yet
  proven to be the correct safe on-foot side of either object.
- Builder strings also include `Vehicle_Drop_NULL`, `Vehicle_Drop_OPTM`,
  `HELIPAD_DROP_GDP`, and `Helipad_Drop_OPTM`. Their semantics and transforms
  still require validation.
- `DisguiseBooth_NY_DT_2025` belongs to archive level
  `NY_Downtown_2025`. The decoded job tree independently confirms that exact
  world name as a `wlTileName` parameter.

The native train script constructs destination and adjacent `WorldLevel`
objects, requests both loads, fades out, performs an initial placement, waits
for both levels, settles, performs a second placement, restores controls, fades
in, and releases both requests. The ferry script independently confirms the
scoped locator form `Locator(name, worldLevel)`. These sources validate the
transition-controller sequence without proving that the proxy may construct
either wrapper outside a natively owned ScriptJob.

The pin prefix-to-level mapping is not simple string replacement. Known names
include `NY_Little_Italy_2318`, `IS_Liberty_Island_1213`,
`IS_Space_Centre_3022`, and special case `NY_Monaco_Tunnel_2413`. Store exact
world-level metadata in the destination catalog rather than guessing at runtime.

## Recommended architecture

The native arbitrary-name event path has failed, so stop trying to stretch it
into a transport service. Keep the working native UI integration and implement
a small custom transition controller that uses verified native streaming,
locator, fade, and player operations.

Put deterministic state and timeout logic in a testable module rather than
inside map hooks. A reasonable state progression is:

```text
Idle
  -> AcquirePlayersAndDestination
  -> FadeOut
  -> RequestDestinationAndNeighborLoads
  -> WaitForLoads
  -> ResolveAuthoredArrival
  -> RemovePlayersFromVehicles
  -> PlaceAndSettlePlayers
  -> FadeIn
  -> ReleaseLoadsAndControls
  -> Idle
```

Every failure before movement must restore controls, fade state, and load
ownership and leave the players at the origin. After movement, cleanup should
complete at the destination rather than attempting an unstreamed rollback.
Only one transition may be active at a time.

## Next steps in order

1. Correct the deterministic fade model by adding `screenClear` as described
   above. Rerun `ExtendedFastTravelStateTests` and preserve the distinction
   between fully black, partially fading, and fully clear.
2. Obtain the result of the already-deployed read-only Downtown booth
   diagnostic before introducing gameplay mutation. Inspect the log for either
   the definition and authored exit transform or a precise unavailable reason.
   If no new diagnostic run has occurred, ask the owner to open the map and
   confirm the Downtown Disguise Booth once; do not expect movement.
3. Add the RVA `0x8E89E0` update hook only after its existing inert-image test
   remains green. The detour must call the original exactly once and advance at
   most one state-machine command afterward. Do not retain the controller,
   current-world, player, level, or locator pointers between frames.
4. Implement a Downtown Disguise Booth-only mutating prototype. Queue only
   stable catalog metadata and the initiating player index from the final map
   dispatcher. On the update thread, reacquire the exact level definition,
   invoke RVA `0x803C60`, reread and validate the manager-owned cached world,
   set force bit `0x02` only if the transition owns that change, and resolve
   `iDisguiseBooth_CMPLX.DisguiseBooth_out` synchronously.
5. Initially permit on-foot players only. Reacquire and validate every active
   player each frame, use `Character_SetAiOverride` as the owned control gate,
   and cancel without movement if a vehicle or ridden-object state is present.
   Do not attempt native vehicle exit until that asynchronous contract is
   proven.
6. Use the native fade manager with a process-lifetime owner token. Wait for a
   fully black observation and a fully loaded destination before the first
   placement. Reacquire the locator and players, call position RVA `0x6709F0`
   and facing RVA `0x66F720`, wait the bounded settling interval, then perform a
   second fully revalidated placement. Give player two an explicitly validated
   offset rather than overlapping both players.
7. Fade clear and clean up only owned state: AI overrides, the native travel
   lock, fade ownership, and the force bit when the cached world identity still
   matches. Every error, timeout, cancellation, and DLL shutdown path must be
   idempotent and release the same ownership it acquired.
8. Keep the first live mutation confined to the Downtown booth and document
   the missing adjacent-level metadata. Do not expand to the other 45 pins
   until this transition survives repeated same-tile, cross-city, timeout,
   focus-loss, and two-player tests. Vehicle/ridden cases should initially
   demonstrate safe rejection rather than travel.
9. Once the controller is stable, add explicit world, adjacent world, arrival
   locator, and player-two placement metadata to the catalog. Validate every
   Vehicle Call-In Point and helipad individually; never derive world names or
   arrival coordinates from pin naming conventions.
10. Remove temporary diagnostic hooks and logging, synchronize
    `docs/extended-fast-travel.md`, run the complete suite, rebuild Release,
    deploy only while the game is stopped, verify matching SHA-256 hashes, and
    obtain final in-game confirmation. Keep the ScriptJob ownership trace as a
    documented fallback; do not fabricate its wrapper or context chain.

## Tests and deployment

The latest deployed diagnostic build passed:

- Release x64 rebuild, with only the pre-existing `Vector3.cpp(16)` C4244
  warning
- `ExtendedFastTravelStateTests`
- `ExtendedFastTravelNativeTests`, including trampoline creation for all seven
  current hooks against `LEGOLCUR_DX11.exe`

Canonical targeted commands are documented in `AGENTS.md`. The full release
workflow is `scripts/Build-Release.ps1 -SkipPackage -GameFolder <game folder>`.
The local game folder is:

```text
D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover
```

Before deployment, confirm `LEGOLCUR_DX11.exe` is not running. Copy
`Release\steam_api64.dll` to the game folder as `steam_api64.dll`, then compare
SHA-256 hashes. Never ask the owner to test an undeployed build.

## Documentation status

`docs/extended-fast-travel.md` contains the current UI, catalog, policy, and
streaming research. Keep it synchronized with evidence-backed architecture
changes; use this handoff for the more detailed failed-diagnostic history and
next-agent sequence.

The runtime diagnostic log is:

```text
D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover\lcu-extended-fast-travel.log
```

Timestamp new diagnostics or use unique milestone text so old failed prototypes
cannot be mistaken for current behavior.
