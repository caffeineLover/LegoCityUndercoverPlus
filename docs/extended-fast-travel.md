# Extended Fast Travel Technical Findings

Extended Fast Travel is technically feasible at the city-map interface, but the
game does not provide a proven generic fast-travel operation for arbitrary map
pins. The current implementation safely extends the native prompt and selection
event for constructed Vehicle Call-In Points, helipads, and Disguise Booths. It
does not yet move players: the next in-game diagnostic must establish whether a
native event subscriber supplies streaming and arrival behavior for those pin
names. Until that is known, writing player coordinates would be unsafe.

This document records the evidence for executable version `1.0.0.15609011`, the
implemented hook boundary, and the remaining work needed for a production-safe
transition.

## Scope and player-facing policy

The approved destination families are:

- 20 Vehicle Call-In Points
- 9 helipads
- 17 Disguise Booths

Native train stations and ferry booths remain entirely native. Ferry travel is
already supported by the game and is deliberately absent from the extension's
catalog and dispatch decisions.

An extended destination is offered only when all of these conditions hold:

- `ExtendedFastTravel=true`
- The destination family's individual setting is enabled
- The visible pin belongs to the exact 46-entry catalog
- Super Fast Travel is unlocked and currently active
- The native global fast-travel lock is clear
- No City Side Mission activity is active

The city map itself remains the authority on construction and activation. The
game exposes the destination pin only after the corresponding object is built or
story-activated, so the extension does not duplicate persistent save reads.

## Configuration

```ini
[fasttravel]
ExtendedFastTravel=false
FastTravelToVehicleCallIns=true
FastTravelToHelipads=true
FastTravelToDisguiseBooths=true
```

The master option is off by default because the complete transport path still
requires runtime validation. The family settings default on so enabling the
master switch opts into all three approved destination types.

## Native map interface findings

### Information panel

The map information-panel routine at RVA `0x25AAF0` has the observed Win64 ABI:

```cpp
void __fastcall UpdateMapInfoPanel(void* panel, void* selectedPin);
```

The selected pin's localization-description identifier is at offset `0x28`. The
routine compares it with the ID for `MAP_ICON_FT_TRAIN_DESC` to decide
whether to render the native `FASTTRAVEL_HERE` action, including the game's
localized text and current control glyph.

The extension recognizes the three supported families by their shipped
description keys:

| Destination family | Description key |
|---|---|
| Vehicle Call-In Point | `MAP_ICON_VEHDROP_DESC` |
| Helipad | `MAP_ICON_HELIPAD_DESC` |
| Disguise Booth | `UI_DISBOOTH_HINT` |

RVA `0x2E2A50` performs a case-insensitive registry lookup and returns a compact
`(table << 24) | entry` identifier; it is not a string hash. A return value of
`UINT32_MAX` means the key was not found. The registry is runtime-initialized,
so resolving IDs during DLL attach is too early. The first live map-panel
callback resolves all four keys after game initialization. It remains on the
native path and retries later if a key is absent; it also fails closed if the
three extended-family IDs collide.

For an eligible extended pin, the detour temporarily replaces only the
description identifier with the train-description identifier, calls the
original routine, and restores the original value before returning. The replacement is scoped by
RAII so every normal return path restores the field. It does not alter the pin
name, identity, transform, activation, or saved state.

### Selection storage and confirmation

The map-controller constructor at RVA `0x227410` and event path at RVA
`0x227F50` establish the selected-name layout:

| Controller offset | Meaning |
|---|---|
| `0x2AA` | Stored name length |
| `0x2B0` | Pointer to current name storage |
| `0x2B8` | 64-byte inline name buffer |

Most paths store a byte count without the null terminator. A ferry replacement
path stores `strlen + 1`; the reader accepts both encodings, removes only an
observed trailing null, and rejects zero lengths, null pointers, and lengths
greater than 64.

The final event dispatcher at RVA `0x229900` has the observed ABI:

```cpp
void __fastcall DispatchFastTravel(MapController* controller);
```

It constructs a `FastTravelSelected` event from the selected name. Its data
structure can carry arbitrary stable pin names; it is not restricted to a train
enum at this point. Static analysis does not prove that a subscriber recognizes
Vehicle Call-In Point, helipad, or Disguise Booth names, which is why the
current milestone forwards the original event as a diagnostic instead of
inventing a teleport.

The final click is checked against the exact destination catalog even though
the prompt is classified by description identifier. This prevents another pin
that happens to reuse a localization description from entering extended dispatch.

## Native eligibility services

### Super Fast Travel

RVA `0x7EFB40` queries whether a Red Brick descriptor is active. The descriptor
for Super Fast Travel is at RVA `0x1177828`. The extension calls this native
query and therefore distinguishes an unlocked Red Brick from one the player has
actually enabled in Extras.

The observed ABI is:

```cpp
int __fastcall IsCheatActive(const void* descriptor);
```

### Global travel lock

RVA `0x2294C0` reports whether the native `FastTravelLock` count is nonzero:

```cpp
bool __fastcall IsFastTravelLocked();
```

The extension only reads this state. It does not decrement, overwrite, or
bypass the lock count. The lock and Red Brick are rechecked when the player
confirms, because activity can change after the information panel was drawn.

The shared side-mission activity tracker supplies an additional conservative
veto for Free Runs, vehicle time trials, and other City Side Mission activities.

## Construction and activation evidence

`MapPins.txt` contains discovery `BreakBuild_*` pins and completed destination
pins as separate records. Super Build save scripts use state 1 to activate the
discovery marker and state 2 to deactivate that marker and activate the final
destination pin. Two prebuilt helipads are activated by story progression.

Consequently, an exact destination pin that is visible and selectable on the
native city map is already the game's authoritative constructed or activated
state. The extension catalog contains only final destination names; no
`BreakBuild_*` name is accepted.

One shipped name is case-sensitive and intentionally unusual:
`VDCar_NY_LCX_2103_Vehdrop`. Changing the lowercase `d` to match the other
records would make that real destination fail the final catalog check.

## Native transport findings

### Trains are not a generic coordinate service

The train scripts know station-specific world levels, carriages, destination
doors, and `FastTravel_Train_*` gizmos. Arrival uses registered fast-travel
doors. There is no verified call that accepts an arbitrary map-pin position and
performs the entire train streaming lifecycle.

### Ferries own a specialized transition

Ferry scripts own their route pairing, boat animation, conversations,
force-loading, arrival locators, and cleanup. This confirms that native ferry
support should remain untouched rather than being reimplemented as extended
travel.

### Map-pin coordinates are insufficient

Vehicle Call-In Point, helipad, and booth pins identify map objects, but the
map position is not a safe on-foot arrival definition. A pin may be centered on
the object, placed above rooftop geometry, or reside in the global `Lego_City`
map while its collision and functional locators live in a district tile.

The native map-pin lookup at RVA `0x8A4180` can resolve a stable name. The
resolved pin's field at offset `0x48` connects to an underlying entity, and RVA
`0x8632C0` participates in resolving it. These observations are useful for a
runtime diagnostic, but no transform or ownership field has yet been proven
safe to consume as an arrival point.

### Destination-specific locator evidence

The Disguise Booth builder contains `DisguiseBooth_Out`, which belongs to the
native exit path and is the strongest current arrival-locator candidate. The
approved behavior is to arrive outside without opening the booth.

Equivalent authored walking locators have not yet been verified for Vehicle
Call-In Points or helipads. A vehicle pad's center can overlap a spawned vehicle
or control panel. A helipad's center can be on a roof, at aerial landing height,
or too close to an edge. Fixed offsets are not acceptable without validating
every placement.

## Hook ownership and lifecycle

Hook preparation and enablement are separate so the feature participates in the
DLL's all-or-nothing startup transaction:

1. With the master option off, no extended-travel hook is created.
2. With it on, both detours are created before either is enabled.
3. A partial creation or enable failure is handled by the existing global
   MinHook rollback.
4. Shutdown first removes all detours through `MH_Uninitialize`, then clears
   cached original pointers, native function pointers, localization IDs,
   catalog options, and hook targets.

The hook typedefs preserve the Win64 ABI. No hook retains map pin or controller
pointers beyond the synchronous native callback. The temporary description
write is restored before the callback returns, and the transport prototype
performs no coordinate or ownership writes.

## Current diagnostic milestone

The implemented milestone does the following when enabled:

1. Recognizes an eligible constructed extended pin in the native information
   panel.
2. Displays the native `FASTTRAVEL_HERE` action.
3. Revalidates the exact selected name and all safety gates on confirmation.
4. Forwards the original `FastTravelSelected` event using that stable name.
5. Leaves trains and ferries on their original path.
6. Suppresses a stale custom confirmation if a safety gate becomes false.

An in-game run must now answer one concrete question: does a native subscriber
perform a transition for any of the three extended pin families? A successful
result would reuse native streaming and placement. The expected alternative is
that the event closes the map but performs no movement because the custom pins
lack the native `reference` metadata present on train destinations.

## Requirements for a complete custom transition

If the diagnostic confirms that no subscriber handles custom names, the proxy
needs a small, single-flight transition controller built only from verified
native calls. Before moving either player it must prove and implement:

- A normal free-roam/activity-state gate beyond the existing side-mission and
  native lock checks
- Destination and neighboring tile force-load ownership
- A readiness callback or polling condition with a finite timeout
- Screen fade and player-input ownership with cleanup on every exit path
- Verified removal of both players from vehicles
- An authored, collision-safe on-foot locator for every destination
- Separate non-overlapping placement for player two
- Collision/physics settling and any required second placement pass
- Release of forced tiles, controls, and transition guards after success or
  cancellation

A timeout before movement must return control at the origin. Once movement has
occurred, cleanup must complete at the destination rather than attempting an
unstreamed cross-city rollback.

## Validation record

The current code passed:

- Release x64 rebuild
- Catalog and policy tests for all 46 destinations
- Settings parsing and default-generation tests
- Free Run, scanner, camera, input, minimap, Red Brick, and proxy regressions
- 22 hook startup, failure rollback, and cleanup scenarios
- Native MinHook trampoline creation for both Extended Fast Travel detours
  against executable `1.0.0.15609011`

The remaining validation is intentionally in-game because static analysis
cannot establish which script/event subscribers are active in the live city
map context or whether they recognize arbitrary `FastTravelSelected` names.
