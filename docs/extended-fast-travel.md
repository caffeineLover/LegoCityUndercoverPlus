# Extended Fast Travel Technical Findings

Extended Fast Travel is technically feasible. The city-map hooks safely extend
the native prompt and selection event for constructed Vehicle Call-In Points,
helipads, and Disguise Booths. The city-context transition first proved itself
at the Downtown Disguise Booth, where it completed a cross-city trip with the
sky, camera, map, and player control intact. The implementation now contains
authored arrival data and queues the same transition for all 46 approved pins;
those newly generalized destinations still require in-game hand validation.

The decisive finding is that a city district such as `NY_Downtown_2025` is a
spatial streaming tile inside the persistent `Lego_City` gameplay context, not
a standalone level destination. The working prototype preserves `Lego_City`,
fades to black, moves the on-foot character to an authored safe transform, and
lets the city's ordinary position-driven spatial streamer activate the new
neighborhood. Earlier attempts either promoted the district tile as the current
world or sent it through the full-level transition controller; both operated at
the wrong ownership layer and produced incomplete game state.

This document records the evidence for executable version `1.0.0.15609011`, the
implemented hook boundary, the successful prototype, its failed predecessors,
the shipped-data derivation for every arrival, and the remaining validation.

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

The master option is off by default while the generalized destination catalog
is hand-validated. The family settings default on so enabling the master switch
opts into all three approved destination types.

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
original routine, and restores the original value before returning. The
replacement is scoped by RAII so every normal return path restores the field.
It does not alter the pin name, identity, transform, activation, or saved state.

### Selection storage and confirmation

The first in-game prototype proved that changing only the information-panel
description produces the native `Travel to here?` panel but not an accept
action. The missing `Z` glyph is meaningful: the map controller never
registered the confirmation button, so the final dispatcher could not run.

The second in-game prototype extended the pin UI-state bit written at RVA
`0x231950`. It produced no accept glyph for either a Vehicle Call-In Point or a
Disguise Booth. This disproved the initial interpretation that bit `0x40` at UI
offset `0x8E` controls the confirmation input. That bit belongs to the native
train/ferry pin presentation path and is not used by the confirmation BAML as
its accept-action source; the extension no longer writes it.

RVA `0x227F50` is the actual map-event handler. For the map-pin selection event
identified by the native descriptor at RVA `0x183FA28`, the event payload holds
the selected pin node at offset `0x10`, an action mode at `0x18`, and three
one-byte action fields at offsets `0x1C`, `0x1D`, and `0x1E`. The native train
path sets these fields after applying its Red Brick and player gates. The
extension identifies the event through its native virtual type query, resolves
the selected pin data through the node's verified `0x20` field, and applies the
stricter extended-travel gates. It does not hard-code `Z`; the native BAML binds
the player's configured accept control.

The third and fourth in-game prototypes logged successful event recognition and
writes to offsets `0x1D` and `0x1E`, both before and after the native handler,
but still produced no accept glyph or final dispatch. The missing field became
clear by tracing the payload back to its publisher at RVA `0x258990`. After the
synchronous publish returns, that routine tests byte `0x1C`; when it is zero,
the routine skips RVA `0x25B160` entirely. RVA `0x25B160` is the downstream
routine that creates the confirmation presentation and transfers bytes `0x1D`
and `0x1E` into its state. Thus, setting only the latter two bytes can never
create an accept action.

The map controller also writes `0x1C` back to false for a non-train pin in one
of its native branches. The extension therefore classifies and gates the pin,
calls the original subscriber, and only then applies all three transient
fields: `0x1C` marks the action handled/available, `0x1D` enables the fast-travel
presentation, and `0x1E` mirrors the native `actionMode == 0` phase value. The
publisher consumes the completed payload immediately after the subscriber
returns. No persistent pin or UI object is modified.

The fifth in-game trace proved that an extended pin reaches RVA `0x25B160` in
the confirmation phase with the same three action-field values used by a train,
yet still has no accept glyph. The remaining distinction is the presentation
row selected by RVA `0x2592B0`. That lookup resolves the pin's presentation
category and searches a native registry whose rows are `0x78` bytes. The row's
category is at offset `0x70`. Vehicle Call-In and Disguise Booth rows describe
their normal map actions; they do not contain the train row's FastTravel accept
action, so setting visibility flags cannot manufacture that missing action.

For an eligible extended pin, the presentation-lookup detour first lets the
native lookup validate and resolve the pin. It then returns the already-loaded
`FastTravelTrain` presentation row from the same registry. The train category
value `0xB2117D0B` is the executable's case-insensitive FNV-1 hash of
`FastTravelTrain`, corroborated by the hash initialization at RVA `0x2319D6`.
This substitution is limited to the return value of one synchronous lookup:
the custom pin, registry, title, description, identity, activation state, and
save data are never modified.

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

The shipped plaintext registrars provide authoritative name pairings rather
than inferred prefixes:

- `SuperBuild_Saves\RegisterSuperCounter.sf` pairs every completed Vehicle
  Call-In Point and helipad pin with its persistent save node.
- `DisguiseBooth_Saves\RegisterSuperCounter.sf` pairs all 17 booth pins with
  their save nodes; in particular, `DisguiseBooth_NY_DT_2025` belongs to
  `DisguiseBooth_Saves.NY_Downtown.2025`.
- The serialized city job tree independently contains
  `wlTileName=NY_Downtown_2025`, proving that this exact world identifier is
  valid native data. Earlier resolver failures were caused by missing context
  ownership, not by an invalid identifier.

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

### The city is a context; districts are streaming tiles

This distinction was the main source of the implementation difficulty. Several
native objects are all called worlds or levels in nearby code, but they do not
have interchangeable ownership or transition semantics:

- `Lego_City` is the persistent free-roam gameplay/job context. It owns or
  coordinates the sky, camera, city map, player presentation, and spatial
  streaming graph.
- Districts such as `NY_Downtown_2025` are spatial cells used by that city
  context. They contain geometry and authored gizmos, but they do not own a
  complete standalone gameplay/job context.
- Full levels and missions use the native full-transition controller and have
  the job data that controller expects. A city tile does not.

The first mutating prototype ensured `NY_Downtown_2025`, called
`SetWorldEnabled(true)` and `RequestStreamingWorld`, then placed Chase at the
booth. Chase reached the correct coordinates, but the promoted tile displaced
or bypassed the `Lego_City` context. The result was a black world with no sky,
a fixed camera, and a black city map. Retaining the tile's enable count after
placement produced the same result, which falsified the hypothesis that cleanup
had merely disabled the destination too early.

The next prototype called the native full-transition routine at RVA `0x7F25B0`
with level-definition index 816. Static analysis showed that this routine
assembles dependencies and owns native transition presentation, so it was a
reasonable candidate. It accepted the request, but the transition never became
playable; the visible symptom was Chase jumping indefinitely against a black
background. The routine was waiting for full-level/job state that a spatial
city tile does not own.

The successful prototype does neither of those things. It leaves `Lego_City`
current, acquires the native travel lock and character override, fades to black,
and writes the authored booth-exit transform while the destination tile may
still be absent. The position change is the same kind of stimulus ordinary city
movement gives the `Lego_City` spatial streamer. The city then loads the
Downtown neighborhood itself, retaining the owning context needed for the sky,
camera, map, controls, and other free-roam systems. This is why a direct position
write was unsafe in the earlier architecture but works in the corrected one:
the important difference is not the write itself, but which world context is
still in control when it occurs.

The successful hand test also exposed a narrower observation bug. The loader
definition record's cached `StreamingLevel*` at `+0xB0` remained null even after
Downtown was visibly playable. The controller therefore did not observe its
expected `IsFullyLoaded` state or perform its second settling placement. It
eventually used the 15-second safety-timeout cleanup, which restored the fade,
character override, and travel lock. This proves that definition `+0xB0` is not
an authoritative readiness signal for position-driven city streaming.

Static analysis then identified the native replacement. RTTI names the manager
with vtable RVA `0xD0B678` as `StreamingLevelAreaManager`. Its event handler at
RVA `0x610D70` updates the position-selected area graph. Before native code
declares that graph usable, flag bit zero at manager `+0x1E1` must be set and
predicate RVA `0x6122C0` must return true. The predicate enumerates the area's
`StreamingLevel` objects and rejects readiness when an enabled level is
incomplete or still present in the streaming manager's requested set.

The first follow-up prototype observed that decision only after the original
area event handler returned. Its hand test still used the full timeout: first
placement completed at `09:45:36.311`, no area-ready milestone appeared, and
cleanup began at `09:45:50.801`. This proved that a direct position write does
not cause another call through the selected area-event boundary, even though
the manager's predicate itself remains the correct native readiness test.

The next revision therefore captures the `StreamingLevelAreaManager*` during
its ordinary events, then polls RVA `0x6122C0` from the already-established
world-update thread only while a transition is armed. Lifetime is not assumed:
the deleting destructor at RVA `0x610870` clears the cached identity before
native destruction begins, and each poll verifies the RTTI-backed vtable RVA
`0xD0B678` before reading manager `+0x1E1` or calling the predicate. When the
city reports ready, the controller performs its second settling placement and
starts fade-in. The 15-second timeout remains as failure cleanup rather than the
normal success path.

### Map-pin coordinates are insufficient

Vehicle Call-In Point, helipad, and booth pins identify map objects, but the
map position is not a safe on-foot arrival definition. A pin may be centered on
the object, placed above rooftop geometry, or reside in the global `Lego_City`
map while its collision and functional locators live in a district tile.

The native map-pin lookup at RVA `0x8A4180` can resolve a stable name. The
resolved pin's field at offset `0x48` connects to an underlying entity, and RVA
`0x8632C0` participates in resolving it. These observations are useful for a
runtime diagnostic, but no transform or ownership field has been proven safe to
consume as an arrival point. The generalized catalog therefore uses transforms
composed from the destination's shipped placement and builder resources rather
than any runtime map-pin coordinate.

### Destination-specific locator evidence

The Disguise Booth builder contains `DisguiseBooth_out`, which belongs to the
native exit path. For `NY_Downtown_2025`, composing the placed
`iDisguiseBooth_CMPLX` transform with this local locator produces
`(167.264507, 2.311178, -312.582525)` and direction `1194`. The successful
prototype uses that authored on-foot arrival and does not open the booth.

The generalized catalog was derived directly from the shipped placement and
builder resources rather than from map coordinates:

| Family | Placement object | Builder-local arrival | Reason |
|---|---|---|---|
| Disguise Booth | `iDisguiseBooth_CMPLX` | `DisguiseBooth_out` at `(1, 0, 0)`, local direction `-3356` | Native booth exit |
| Vehicle Call-In | `iVEHICLE_DROP_GSB` in each `sb_vdp` resource | `P_pup6` at `(5.092254, 0.225000, 1.210995)` | Authored ground pickup beside the completed pad, clear of its vehicle spawn center |
| Helipad | `iHelipad_Drop_ANIM`/`Helipad_Drop_ANIM`, or prebuilt `iHelipadDrop_PreBuilt_CMPLX` | `P_pup4` at `(0.193485, 0.225000, 1.480716)` | Authored rooftop/ground pickup in the completed builder, not the aerial drop point |

The builder pickup locations are deliberately used as geometric evidence, not
as live objects: a pickup is authored at a character-reachable ground position,
and its serialized transform remains valid even if gameplay has already
collected or removed that pickup. This avoids the vehicle pad's
`VEHICLE_DROP_GDP` and the helipad's `HELIPAD_DROP_GDP`, both of which describe
the delivery/landing operation rather than a safe on-foot arrival.

The `.giz` direction is a 16-bit turn where 65,536 units equal one revolution.
For parent position `(px, py, pz)`, parent direction `d`, and builder-local point
`(lx, ly, lz)`, the catalog uses:

```text
a = d * 2*pi / 65536
x = px + cos(a)*lx + sin(a)*lz
y = py + ly
z = pz - sin(a)*lx + cos(a)*lz
direction = (d + localDirection) mod 65536
```

The equation reproduces the independently live-observed Downtown booth exit to
floating-point precision. It was then applied to all serialized placements.
The resulting values are compiled into the immutable destination catalog, so
the asynchronous transition retains only a pointer to process-lifetime static
data. It never retains a map controller, UI pin, native locator, or streaming
world pointer.

Two placement irregularities are important for future archive work:

- `DisguiseBooth_WI_FL_0707` is the map/save name, but its actual
  `iDisguiseBooth_CMPLX` placement is in `wi_farmlands_0708.giz`.
- `VDCar_NY_LCX_1805_VehDrop` is placed by
  `ny_uptown_1805_sb_vdp.giz`; the map name and placement directory use
  different district labels.
- The SF Residential helipad placement object is named
  `Helipad_Drop_ANIM` without the leading `i` used by the other constructed
  helipads.
- The Times Square and Monaco Tunnel helipads are prebuilt complexes rather
  than `sb_hel` Super Builds.

The complete compiled arrival table is:

| Pin | X | Y | Z | Direction |
|---|---:|---:|---:|---:|
| `VDCar_IS_SC_3222_VehDrop` | 537.953597 | 4.648364 | -221.731767 | 22028 |
| `VDCar_NY_BE_2310_VehDrop` | 259.838871 | 2.592321 | 140.945800 | 49152 |
| `VDCar_NY_CT_1717_VehDrop` | 66.870579 | 2.209051 | -81.433623 | 16384 |
| `VDCar_NY_DT_1924_VehDrop` | 115.397610 | 3.286635 | -280.606933 | 16384 |
| `VDCar_NY_DT_2124_VehDrop` | 208.356422 | 1.953480 | -266.338949 | 54252 |
| `VDCar_NY_DTE_2321_VehDrop` | 251.931576 | 2.294750 | -190.033145 | 53706 |
| `VDCar_NY_DTW_1820_VehDrop` | 107.722920 | 2.356250 | -175.472364 | 13472 |
| `VDCar_NY_LCX_1805_VehDrop` | 110.768177 | 2.023305 | 270.018586 | 16384 |
| `VDCar_NY_LCX_2103_Vehdrop` | 185.714465 | 1.983237 | 326.947685 | 11288 |
| `VDCar_NY_LI_2315_VehDrop` | 260.107894 | 2.911045 | -7.855524 | 46426 |
| `VDCar_NY_LI_2318_VehDrop` | 263.822123 | 2.256611 | -109.366703 | 57894 |
| `VDCar_NY_TS_1712_VehDrop` | 76.677982 | 2.206915 | 71.154732 | 36964 |
| `VDCar_NY_UT_1503_VehDrop` | 21.584651 | 1.862012 | 343.229557 | 32768 |
| `VDCar_NY_UT_1606_VehDrop` | 41.802932 | 1.862012 | 245.892284 | 0 |
| `VDCar_SF_DO_0815_VehDrop` | -178.306694 | 1.281960 | -21.635704 | 6188 |
| `VDCar_SF_DO_0918_VehDrop` | -173.089284 | 6.195793 | -109.541356 | 24030 |
| `VDCar_SF_RD_0922_VehDrop` | -174.559140 | 3.525070 | -225.411247 | 57344 |
| `VDCar_WI_FL_0705_VehDrop` | -225.945800 | 13.623992 | 287.972416 | 32768 |
| `VDCar_WI_FL_0708_VehDrop` | -213.529330 | 5.267162 | 200.269247 | 16926 |
| `VDCar_WI_FO_0902_VehDrop` | -173.454157 | 14.892472 | 382.995783 | 32040 |
| `VDHeli_IS_PI_1426_HeliPad` | -9.330523 | 7.267114 | -335.035552 | 57344 |
| `VDHeli_IS_SC_3423_HeliPad` | 590.871701 | 17.223138 | -244.008350 | 32768 |
| `VDHeli_NY_DTW_1722_HeliPad` | 70.256250 | 5.991362 | -209.778220 | 56618 |
| `VDHeli_NY_LCX_1903_HeliPad` | 147.110284 | 5.067865 | 332.774693 | 7098 |
| `VDHeli_NY_MT_2413` | 289.133322 | 19.307079 | 39.353790 | 30394 |
| `VDHeli_NY_TS_1712` | 64.504424 | 16.076248 | 64.070868 | 58240 |
| `VDHeli_SF_DO_0917_HeliPad` | -165.652601 | 7.421138 | -69.173968 | 60986 |
| `VDHeli_SF_RD_0822_HeliPad` | -185.143887 | 8.000664 | -220.516018 | 0 |
| `VDHeli_WI_FO_0803_HeliPad` | -205.560696 | 16.002630 | 346.769840 | 0 |
| `DisguiseBooth_IS_LI_1213` | -82.886962 | 1.272404 | 40.524355 | 14848 |
| `DisguiseBooth_IS_PI_1525` | 22.393511 | 1.016127 | -317.695496 | 62180 |
| `DisguiseBooth_IS_SC_3022` | 478.061554 | 0.828584 | -229.747421 | 29412 |
| `DisguiseBooth_NY_BE_2310` | 267.104675 | 2.395273 | 121.245827 | 29412 |
| `DisguiseBooth_NY_CP_1710` | 73.990148 | 0.716333 | 131.582914 | 29046 |
| `DisguiseBooth_NY_CT_1818` | 111.685349 | 2.029769 | -92.593735 | 29412 |
| `DisguiseBooth_NY_DT_2025` | 167.264507 | 2.311178 | -312.582525 | 1194 |
| `DisguiseBooth_NY_DTE_2321` | 246.085648 | 2.050909 | -185.009705 | 62180 |
| `DisguiseBooth_NY_DTW_1922` | 140.033736 | 3.875134 | -219.680514 | 35602 |
| `DisguiseBooth_NY_LCX_2005` | 154.008533 | 1.637018 | 292.074004 | 19218 |
| `DisguiseBooth_NY_LI_2416` | 275.640564 | 2.702910 | -57.814499 | 62180 |
| `DisguiseBooth_NY_TS_1714` | 61.934793 | 1.917329 | 8.282015 | 55990 |
| `DisguiseBooth_NY_UT_1605` | 33.399200 | 1.637013 | 279.509049 | 4836 |
| `DisguiseBooth_SF_DO_0918` | -154.408377 | 5.069351 | -102.603642 | 3926 |
| `DisguiseBooth_SF_RD_1022` | -145.051605 | 3.336434 | -225.369003 | 62180 |
| `DisguiseBooth_WI_FL_0707` | -232.742915 | 5.042727 | 212.575240 | 64548 |
| `DisguiseBooth_WI_FO_0803` | -200.158844 | 13.608097 | 357.956329 | 62180 |

### Serialized ScriptJob ownership

GAME7's `jobs/lcu.lego_city.jobleveltree` is a readable `JobE 0.2 JobTree`
resource. A read-only parser found 1,518 job nodes, 1,136 serialized `Script`
component records, and 550 script paths. Each component refers to its job node
and script by ordinal and carries its authored parameters. The corresponding
plaintext `.sf` sources are in GAME4.

This data confirms that a ScriptJob is not created from a script filename
alone. `ScriptJobComponent::Manager` deserializes a component and converts its
descriptor index into a pointer to a manager-owned, reference-counted
descriptor before it creates `JobScriptContext`. Save-data leaves such as the
Downtown booth and call-in nodes contain no Script component; their parent
registrars own the code. A proxy-created path, wrapper, or partial component
would therefore violate the native ownership contract.

The relevant native owner chain is:

```text
JobSystem (global pointer RVA 0x17ECA08)
  -> JobManager (0x6D0 bytes)
  -> embedded ScriptJobComponent::Manager at +0x308
  -> manager-owned Script descriptor
  -> ScriptJobComponent
  -> owned JobScriptContext
```

JobSystem virtual slot `+0x118` at RVA `0x0DD950` receives a loader-owned
resource object, allocates the JobManager, and calls manager load RVA
`0x0DE6D0`. That load derives a `.%s.jobleveltree` path from the resource
argument and performs the native deserialization. The request owner, calling
thread, completion notification, and safe way to request an isolated resource
remain unproven; none of these RVAs is approved for a direct call.

### `WorldLevel` and scoped `Locator` wrappers

The `WorldLevel` script wrapper is a thin `0x28`-byte VM object. Its native
`WorldLevel*` is stored at `+0x20`; wrapper construction at RVA `0x65A120`
does not create, retain, or request that native world. The name constructor at
RVA `0x65A270` first obtains the current world search root through its script
owner, then calls the global manager and RVA `0x606B80`. Manager search RVA
`0x60CBB0` and rooted hierarchy search RVA `0x60CCD0` only enumerate existing
native objects. They are lookup paths, not a load-on-miss service.

The scoped `Locator(name, worldLevel)` path is better understood. Its
`0x60`-byte wrapper stores the locator name at `+0x38`, the native world at
`+0x40`, and the resolved locator reference at `+0x48`. Resolver RVA
`0x5B3EA0` follows the supplied world's locator root at `+0x98`, resolves the
authored name through RVA `0x58A6F0`, and installs the result with the native
reference-assignment routine at RVA `0x0C5500`.

The native locator returned by RVA `0x58A6F0` exposes its authored position as
three floats at `+0x88`, `+0x8C`, and `+0x90`, with its authored direction at
`+0x94`. Multiple native consumers copy those exact fields; RVA `0xA2C6B1`
copies all three coordinates plus the direction, while the
`Locator.GetDirection` action at RVA `0x5B3F40` independently reads `+0x94`.
This supports a synchronous read-only transform diagnostic after legitimate
world and locator acquisition. It does not make the pointer safe to retain
across a manager reset.

Therefore, once a legitimate destination world has been acquired and kept
alive, scoped locator resolution does not require a second arbitrary world
search root. The successful prototype supersedes the earlier plan to acquire a
district as an independent destination: the legitimate owner is the persistent
`Lego_City` context, and ordinary position-driven city streaming should remain
responsible for district lifetime. Fabricating either script wrapper would not
establish that ownership and is not an acceptable shortcut.

### Loader-owned level-definition route

Authored level definitions live in a global table whose pointer is at RVA
`0x1C7EB80` and count at RVA `0x1C7EB6C`. Records are `0x188` bytes, store the
exact world name at `+0x70`, and cache a manager-owned `StreamingLevel*` at
`+0xB0`. RVA `0x805A00` performs the native exact-name lookup.

The table is populated from the authoritative `levels\\levels.txt` resource.
Startup code at RVA `0xA33207` calls parser RVA `0x805FE0` with a maximum of
`0x4B0` records and the address of the global count; RVA `0xA33213` stores its
returned array in the global table pointer. A full disassembly search found no
other direct store or clear of that pointer. This is strong evidence that the
definition array is process-wide, while the pointers cached inside its records
remain subject to their individual owners' lifetimes.

RVA `0x803C60` is used by the game to ensure a definition has a native world.
If the global manager has no matching world, it allocates a `0x2D0`-byte
`StreamingLevel`, constructs it through RVA `0x60A2B0`, registers it through
RVA `0x606210`, and caches it in the definition. RTTI verifies vtable RVA
`0xD0B050` as `StreamingLevel`. The native constructor receives the authored
name and resource metadata, including its `levels\\%s` path; the proxy does not
need to invent those fields.

The two direct callers are the definition setup path at RVA `0x807930` and the
game's full-transition retry at RVA `0x807E3C`. The latter passes the force
argument and retries transition routine RVA `0x7F25B0`. This explains the
earlier null-root lookup: valid definitions can remain lazy until the native
transition path instantiates them.

This route was the preferred acquisition candidate before the successful city-
context experiment. It remains useful for diagnostics and authored metadata,
but it must not be used to promote a district tile into a standalone current
world. The definition record does not own deletion of the cached world; the
global world manager owns the `StreamingLevel` lifecycle.

RVA `0x7B34C0` also walks the existing global array during runtime reset work.
It updates per-definition auxiliary state and invokes RVA `0x7EDF70`, but does
not replace or clear the array. That observation narrows the remaining risk:
the array and authored name are stable enough for a bounded synchronous lookup,
but definition `+0xB0` is still a borrowed pointer that must not be retained
across frames until the manager's request/release contract is known. The formal
process-shutdown deallocation path has not yet been identified.

The loader route was useful for proving names, definitions, and locator
structure, but it is not the working transport owner. In the successful hand
test, definition `+0xB0` stayed null while the destination became playable.
Consequently, a cached pointer in this record must not be treated as proof that
a city tile is absent, unplayable, or not spatially active. The persistent city
streamer can own a playable neighborhood without publishing that object through
this cache.

The object-level readiness predicates are also identified.
`WorldLevel.IsLoaded` resolves the loadable leaf through RVA `0x60CDB0` and
requires bit `0x04` at leaf `+0x2C8` to be clear. `WorldLevel.IsFullyLoaded`
additionally requires bit `0x08` to be clear. These predicates are valid when
the correct native object is available, but definition `+0xB0` cannot be the
sole route to that object during position-driven city streaming. The transition
must retain a finite timeout while a more authoritative city readiness signal
is identified.

The final character placement chain is also identified.
`CharacterAction_Teleport` executes at RVA `0x114DD0`. After the script layer
resolves the character and converts the locator argument to a position, it
calls RVA `0x6709F0` with the native character and a four-float position, then
optionally calls RVA `0x66F720` to apply the requested direction. These are
evidence for the controller. The Downtown prototype now uses these operations
after reacquiring and validating the on-foot character on the game update
thread. Vehicle removal, co-op placement, and safe arrival transforms for the
other 45 destinations remain unproven.

## Main-thread update and transition ownership evidence

RVA `0x8E89E0` provides the non-blocking per-frame update boundary used by the
prototype. An earlier analysis incorrectly labeled its second argument as the
current world. Disassembly of the caller at RVAs `0xA48260` and `0xA48331`
shows that it passes the active character obtained from owner field `+0xBB0`.
The corrected ABI is therefore:

```cpp
void __fastcall UpdateWorldSystems(void* controller,
	void* activeCharacter, int* updateResult);
```

The detour calls the original exactly once, then advances the transition state
machine. This keeps character movement, fade operations, lock ownership, and
cleanup on the established game update path rather than inside a map callback.
The prototype does not depend on the second argument, so correcting its meaning
does not change the live call behavior, but the distinction matters for future
reverse engineering and ABI documentation.

Player lookup should also be repeated at each controller step instead of
retaining a raw player pointer. RVA `0x67A530` takes a zero-based player index,
reads the global player array at RVA `0x1C74920` through accessor RVA
`0x6782C0`, and returns null unless the slot's active bits at `+0x320` and
`+0x3E0` are valid. The world update itself uses this accessor for player zero,
and other native callers explicitly query indices zero and one. RVA `0x66AAC0`
returns the slot's native gameplay object at `+0xAA8`; RVA `0x7EF080` follows
the slot's active character chain and returns its `+0xBB0` character pointer
only when the required `+0xB18` owner exists. These are acquisition facts, not
permission to retain either result across a streaming frame.

The native map controller independently corroborates this ownership model. RVA
`0x227AE0` reads the initiating player index from controller `+0x328`, reacquires
that slot through RVA `0x6782C0`, and then obtains its gameplay object through
RVA `0x66AAC0`. A custom transition request should capture only the initiating
index and stable catalog metadata; it should reacquire players zero and one at
each phase and cancel safely if required objects disappear.

The global native fast-travel lock at RVA `0x183EA48` is a count, not a Boolean
that the mod may overwrite. RVA `0x227630` initializes an owner byte and, when
requested, increments the count and marks that byte. RVA `0x228680` clears and
decrements only when the same owner byte is set. The custom controller may use
one private owner byte with this balanced pair, provided both calls remain on
the game update thread and every terminal path releases it. The initializer
must never be called again while that byte is already true because it clears
the byte before incrementing.

## Native screen-fade evidence

RTTI identifies the script actions `FadeScreen` and `IsScreenFaded`. The
`FadeScreen` action executes at RVA `0x1078F0`; `IsScreenFaded` executes at RVA
`0x1081B0`. Both delegate to the same native fade manager pointer at RVA
`0x1C7FD48`.

The relevant native operations are now evidence-backed:

- RVA `0x605770` selects fade stage `6` for the current fade object.
- RVA `0x605830` starts a fade mode and forwards a caller-owned identity token
  to the fade object's virtual operation. Mode `2` increases opacity toward
  black; mode `1` decreases opacity toward clear.
- RVA `0x6057D0` writes the fade's starting opacity. `0.0f` is clear and
  `1.0f` is fully black.
- RVA `0x6055A0` reads that amount, returning `0.0f` if no fade object exists.

Two adjacent native helper routines at RVAs `0x200E0` and `0x20140` reproduce
the exact mode/amount pairs: mode `2` plus `0.0f` begins fade-to-black, while
mode `1` plus `1.0f` begins fade-to-clear. This is independently confirmed by
the shipped train script: `FadeScreen(true, ...)` uses the first pair before
teleporting, and `FadeScreen(false)` uses the second after placement. The custom
controller should use a process-lifetime static owner token rather than
borrowing a script action's transient name storage. It must record whether it
initiated the fade, wait with a finite timeout, and request mode `1`/`1.0f` on
every cleanup path after it has taken fade ownership. A read of the global
amount alone cannot prove ownership, so the controller must never clear a fade
that it did not initiate.

## Hook ownership and lifecycle

Hook preparation and enablement are separate so the feature participates in the
DLL's all-or-nothing startup transaction:

1. With the master option off, no extended-travel hook is created.
2. With it on, all ten current detours are created before any is enabled. Six
   implement the map UI path, one preserves the previously verified JobSystem
   trampoline, one advances the transition on the world-update path, and one
   captures the native city-area manager. The final detour clears that borrowed
   manager identity at its deleting-destructor boundary.
3. A partial creation or enable failure is handled by the existing global
   MinHook rollback.
4. Shutdown first removes all detours through `MH_Uninitialize`, then clears
   cached original pointers, native function pointers, localization IDs,
   catalog options, transition ownership state, and hook targets.

The hook typedefs preserve the Win64 ABI. No hook retains map pin or controller
pointers beyond the synchronous native callback. The temporary description
write is restored before the callback returns. The Downtown transport prototype
makes its ownership and coordinate changes only from the game-thread update
detour and balances the fade, AI override, and travel lock through one cleanup
path.

## Current implementation milestone

The implemented milestone does the following when enabled:

1. Recognizes an eligible constructed extended pin in the native information
   panel.
2. Marks its native pin UI state as fast-travel eligible and displays the native
   `FASTTRAVEL_HERE` action.
3. Revalidates the exact selected name and all safety gates on confirmation.
4. Preserves the original `FastTravelSelected` event as the native UI-completion
   boundary; custom extended names have no native transport subscriber.
5. Looks up the selected pin's immutable authored arrival and queues one
   single-flight request on the game update thread for any of the 46 catalog
   destinations.
6. Preserves `Lego_City`, acquires the travel lock and character override, fades
   to black, and places the on-foot character at the authored booth exit.
7. Leaves `Lego_City` to activate the destination through its ordinary
   position-driven spatial streamer.
8. Restores the fade, character override, and travel lock through bounded
   cleanup.
9. Leaves trains and ferries on their original path and suppresses a stale
   custom confirmation if a safety gate becomes false.

The owner hand-tested the original Downtown path successfully: travel completed and the
destination retained the sky, following camera, usable city map, controls, and
normal free-roam state. This is the first transport architecture that preserves
the complete city context.

The transition still supports one on-foot initiating player, but the transport
gate and authored arrival catalog now cover all 46 approved destinations. The
generalized build must be hand-tested across each family and representative
ground, rooftop, island, same-tile, and cross-city cases before release. The
readiness path polls the `StreamingLevelAreaManager` decision from the
world-update thread using the destructor-guarded manager identity described
above. The Downtown hand test confirmed the intended sequence: first placement at
`13:54:06.898`, city-area readiness at `13:54:06.914`, second placement at
`13:54:07.138`, and completed fade cleanup at `13:54:07.915`. Normal completion
therefore took about one second after first placement instead of falling through
to the 15-second safety deadline.

## Requirements for completing and generalizing the transition

The proxy now has a small, single-flight transition controller built from
verified native calls and a complete authored catalog. Before release, it still
needs:

- A normal free-roam/activity-state gate beyond the existing side-mission and
  native lock checks
- Verified removal of both players from vehicles
- Separate non-overlapping placement for player two
- Repeated same-tile, cross-city, island, rooftop, focus-loss, cancellation,
  and activity-state validation
- Hand validation that each builder pickup-derived arrival is clear after the
  completed object replaces its construction state

A timeout before movement must return control at the origin. Once movement has
occurred, cleanup must complete at the destination rather than attempting an
unstreamed cross-city rollback.

## Validation record

Earlier milestones passed:

- Release x64 rebuild
- Catalog and policy tests for all 46 destinations
- Settings parsing and default-generation tests
- Free Run, scanner, camera, input, minimap, Red Brick, and proxy regressions
- 22 hook startup, failure rollback, and cleanup scenarios
- Native MinHook trampoline creation for the then-current Extended Fast Travel
  detours against executable `1.0.0.15609011`

At the owner's request, no automated tests were run for the final diagnostic
iterations. The city-context-preserving build with SHA-256
`4C447CEE0BEA79262C444C999366D70EBCB33CE05581FFA289B4C0A60ECF97E5`
was successfully hand-tested at the Downtown Disguise Booth.

The successful runtime log recorded preservation of `Lego_City`, fade and lock
acquisition, first placement, and cleanup. Its final snapshot still showed a
null destination world in the level-definition cache, followed by committed
cleanup after approximately 15 seconds. That combination is the evidence that
position-driven city streaming succeeded independently of definition `+0xB0`
and that readiness detection, rather than transport ownership, is now the next
technical problem.

The event-only area-readiness build completed a Release x64 rebuild with no
errors and the pre-existing `Vector3.cpp` conversion warning. It was deployed
with matching source and destination SHA-256
`9218C9E126B7A26837EB4FB546239AFA304BB227597D1FD2FFE5C2BEBDC48E3B`.
Its hand test still reached timeout, proving that the event boundary is not
re-entered after direct placement.

The destructor-guarded polling revision also completed a Release x64 rebuild
with no errors and the same pre-existing warning. It was deployed with matching
source and destination SHA-256
`79C921323E1A35E59AA9F17992FAA009A09AE561A631A2EB483721D2DD3B4F7F`.
No automated tests were run. The owner reported that the result felt perfect,
and the runtime log independently confirmed native readiness 16 milliseconds
after first placement, the settling pass 224 milliseconds later, and completed
fade cleanup 777 milliseconds after that. The safety timeout was not used.

The all-destination catalog revision completed a full Release x64 rebuild and a
subsequent targeted rebuild with no errors; the full rebuild reported only the
pre-existing `Vector3.cpp` conversion warning. Per the owner's instruction, no
automated tests were run. The DLL was deployed while the game was stopped, and
the source and installed SHA-256 hashes both matched
`7BE9C464B3B051CDC3735547DF54EEB8F14B54FB009512191C94DE6BD2A3F082`.
This build removes the Downtown-only dispatch gate and provides authored static
arrivals for all 20 Vehicle Call-In Points, 9 helipads, and 17 Disguise Booths.
The newly generalized destinations are awaiting hand validation.
