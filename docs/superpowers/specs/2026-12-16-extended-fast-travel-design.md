# Extended Fast Travel Design

**Date:** 2026-12-16  
**Target:** LEGO City Undercover PC executable `1.0.0.15609011`  
**Status:** Proposed for user approval

## Intent

Extend the city map's existing fast-travel experience so a player who is
cleaning up remaining collectibles can travel directly to constructed Vehicle
Call-In Points, constructed helipads, and constructed Disguise Booths. The
feature must feel like native map fast travel, must retain the Super Fast
Travel Red Brick requirement, and must never permit a teleport that can break
a mission or timed activity.

Native train-station and ferry fast travel remain owned entirely by the game.
The mod must forward those selections without changing their eligibility,
interface, animation, streaming, or arrival behavior.

## Goals

- Add map fast travel to constructed or previously activated Vehicle Call-In
  Points.
- Add map fast travel to constructed helipads.
- Add map fast travel to constructed Disguise Booths.
- Place every active player safely on foot outside the destination.
- Reuse the native map, fast-travel prompt, Red Brick query, activity locks,
  fades, streaming primitives, and character teleport routines wherever the
  executable exposes a verified interface.
- Preserve normal map navigation and waypoint behavior.
- Preserve native train and ferry fast travel exactly.
- Support one-player and local two-player games.
- Fail closed when destination state, activity state, or streaming readiness
  cannot be proved.

## Non-Goals

- Do not add a separate destination menu or a fast-travel hotkey.
- Do not add crash mats, challenge markers, mission entrances, collectible
  markers, or arbitrary map coordinates as destinations.
- Do not automatically open a Disguise Booth after arrival. The player arrives
  outside and may enter it normally.
- Do not automatically call a vehicle or helicopter after arrival.
- Do not change native train or ferry availability.
- Do not add `FastTravelToFerries`; ferries are already native fast-travel
  destinations.
- Do not support executable builds other than `1.0.0.15609011` without a new
  RVA and behavior verification pass.

## Anti-Goals

The feature is considered incorrect even if it appears to work in a simple
test when it does any of the following:

- Teleports to a map pin's raw coordinates without validated streaming and
  collision metadata.
- Places a player inside a booth, call-in pad, helicopter, wall, obstacle, or
  unloaded tile.
- Allows travel during a story mission, Free Run, vehicle time trial, side
  mission, minigame, cutscene, scripted transition, or another activity that
  owns the player.
- Makes an unconstructed destination usable.
- Treats possession of the Super Fast Travel Red Brick as sufficient when the
  player has disabled it in Extras.
- Reimplements or reroutes native train or ferry travel.
- Uses speculative memory writes or an unverified Win64 signature.

## User-Visible Behavior

When `ExtendedFastTravel` and the destination type's option are enabled, an
eligible constructed destination selected on the city map exposes the game's
existing fast-travel action and confirmation. Confirming closes the map,
performs a native-style faded transition, and leaves all active players on foot
outside the destination. It does not activate the destination's normal
interaction.

An ineligible or disabled pin behaves exactly as it does without the mod.
Unconstructed pins remain unavailable. Selecting a train station or ferry uses
the unmodified native code path.

Extended fast travel is unavailable unless the Super Fast Travel Red Brick is
both unlocked and enabled. If an activity starts, destination eligibility
changes, or another transition begins before confirmation completes, the
request is rejected without moving the player.

## Configuration

Add the following section to generated and example configuration:

```ini
[fasttravel]
ExtendedFastTravel=false
FastTravelToVehicleCallIns=true
FastTravelToHelipads=true
FastTravelToDisguiseBooths=true
```

`ExtendedFastTravel` defaults to `false` so installing a new release preserves
native travel behavior until the player opts in. The three type switches
default to `true`, allowing the master switch to enable the full feature while
still supporting narrower combinations.

The type switches have no effect while `ExtendedFastTravel=false`. No setting
may affect native train or ferry travel.

## Reverse-Engineering Findings

### Native fast-travel categories

The executable contains native `FastTravelUI`, `FastTravelPinInterface`, and
`FastTravelEventData` types. Its fast-travel map-pin filter at RVA `0x231950`
explicitly recognizes the hashed names `FastTravelTrain` and
`FastTravelFerry`. It does not recognize a vehicle-drop, helipad, or disguise
booth fast-travel category.

The archive contains a `mapiconfasttravelheli` texture, but the executable has
no `FastTravelHeli` string or corresponding selection path. The texture is not
evidence of a completed helicopter fast-travel implementation.

### Native selection and Red Brick check

The native fast-travel action dispatches `OnFastTravel` / `FastTravelSelected`
event data in the map controller around RVA `0x229900`. The map prompt update
around RVA `0x25AC17` checks destination eligibility and then queries the named
Red Brick descriptor for `CHEAT_FASTFAST_TRAVEL` through RVA `0x7EFB40`.

The Red Brick query walks the native cheat table and returns the game's active
state. The extension must call this native query; it must not infer activation
from save bits or from ownership alone.

### Native activity lock

The executable defines `FastTravelLock` and `FastTravelLock_Player` add-ons.
Native add-ons maintain a global lock count, and the query at RVA `0x2294C0`
returns whether at least one lock is active. Existing map paths consult this
state. Extended eligibility must preserve this veto and add conservative
activity checks; it must never decrement, overwrite, or bypass the game's lock
counter.

### Train implementation

`train_setup/train_control.sf` is not a generic coordinate teleport. It knows
specific station world levels, train/carriage locators, destination doors, and
the `FastTravel_Train_*` gizmo names. Its arrival path calls
`DoFastTravelDoor` or triggers the registered door. Passing a call-in point or
booth coordinate into this workflow is not supported.

### Ferry implementation

Ferries already use `#FastTravelFerry` registration and the native
`FastTravelFerry` map category. `tile_fasttravel_ferry/ferryspawn.sf` contains
three bidirectional native routes:

- `SF_Residential_0823` and `IS_Prison_Island_1525`
- `NY_Downtown_East_2320` and `IS_Space_Centre_3022`
- `NY_Central_Park_1608` and `IS_Liberty_Island_1113`

The ferry script owns its vehicle animation, conversations, force-loading,
arrival locator, and cleanup. The mod must immediately forward ferry
selections and must not include them in the custom destination registry.

### Vehicle Call-In Points

The story construction script demonstrates the persistent and map state used
by a constructed call-in point:

- A save job such as `SuperBuild_Saves.WI_Farmlands.0708_VD`
- A City Objective data node such as `WI_FL_0708_VehDrop`
- A stable global map locator such as `VDCar_WI_FL_0708_VehDrop`
- A tile-local functional locator such as `VD_Loc`

Construction activates the map locator and completes the objective. The global
map locator can live in `Lego_City`, while the usable pad and its collision live
in a streamed district tile. This proves that map-pin position alone is not a
safe arrival definition.

### Helipads

`helicopter_hotspots/helicopter_hotspots.sf` contains native landing hotspots
for nine real helipad locations, distinct from crash mats. Eligibility uses
persistent values including `Built_0822`, `bBlackwell`, `Built_SF_Docks`,
`Built_WI_Forest`, `Built_NY_Airport`, `Built_NY_DTW`,
`Built_NYTimesSquare`, `Built_IS_Space`, and `Built_IS_Prison`.

These hotspots are activated for helicopter landing and do not implement map
fast travel. Arrival must use a verified on-foot locator by the helipad's
control panel, not the aerial landing center and not a crash-mat locator.

### Disguise Booths

`disguisebooth_saves/registersupercounter.sf` defines exactly 17 persistent
booth entries. Each entry pairs a `DisguiseBooth_Saves.*` job with a stable
`DisguiseBooth_*` map locator. The script activates the map pin only when
`nState == 1`, which is the authoritative constructed state for booths.

| District/tile | Save job | Map locator |
|---|---|---|
| SF Docks 0918 | `DisguiseBooth_Saves.SF_Docks.0918` | `DisguiseBooth_SF_DO_0918` |
| WI Farmlands 0707 | `DisguiseBooth_Saves.WI_Farmlands.0707` | `DisguiseBooth_WI_FL_0707` |
| WI Forest 0803 | `DisguiseBooth_Saves.WI_Forest.0803` | `DisguiseBooth_WI_FO_0803` |
| NY Downtown 2025 | `DisguiseBooth_Saves.NY_Downtown.2025` | `DisguiseBooth_NY_DT_2025` |
| NY Downtown East 2321 | `DisguiseBooth_Saves.NY_Downtown_East.2321` | `DisguiseBooth_NY_DTE_2321` |
| NY Little Italy 2416 | `DisguiseBooth_Saves.NY_Little_Italy.2416` | `DisguiseBooth_NY_LI_2416` |
| NY Beach 2310 | `DisguiseBooth_Saves.NY_Beach.2310` | `DisguiseBooth_NY_BE_2310` |
| NY Airport 2005 | `DisguiseBooth_Saves.NY_Airport.2005` | `DisguiseBooth_NY_LCX_2005` |
| NY Uptown 1605 | `DisguiseBooth_Saves.NY_Uptown.1605` | `DisguiseBooth_NY_UT_1605` |
| NY Central Park 1710 | `DisguiseBooth_Saves.NY_Central_Park.1710` | `DisguiseBooth_NY_CP_1710` |
| NY Times Square 1714 | `DisguiseBooth_Saves.NY_Times_Square.1714` | `DisguiseBooth_NY_TS_1714` |
| NY Chinatown 1818 | `DisguiseBooth_Saves.NY_Chinatown.1818` | `DisguiseBooth_NY_CT_1818` |
| NY Downtown West 1922 | `DisguiseBooth_Saves.NY_Downtown_West.1922` | `DisguiseBooth_NY_DTW_1922` |
| Liberty Island 1213 | `DisguiseBooth_Saves.IS_Liberty_Island.1213` | `DisguiseBooth_IS_LI_1213` |
| Space Centre 3022 | `DisguiseBooth_Saves.IS_Space_Centre.3022` | `DisguiseBooth_IS_SC_3022` |
| Prison Island 1525 | `DisguiseBooth_Saves.IS_Prison_Island.1525` | `DisguiseBooth_IS_PI_1525` |
| SF Residential 1022 | `DisguiseBooth_Saves.SF_Residental.1022` | `DisguiseBooth_SF_RD_1022` |

The builder contains `DisguiseBooth_SW`, `DisguiseBooth_CMPLX`, and
`DisguiseBooth_Out`. `DisguiseBooth_Out` is the first safe-arrival candidate
because it belongs to the native booth exit path. Every placed booth still
requires runtime/static validation that the locator resolves in its owning
tile and leaves both players clear of the booth collision.

The official Nintendo manual independently describes Disguise Booths as
constructed objects that allow disguise selection only after entering them:
<https://www.nintendo.com/eu/media/downloads/games_8/emanuals/wii_u_6/lego_city_undercover/ElectronicManual_WiiU_LegoCityUndercover_en.pdf#page=9>.
Arrival outside the booth therefore preserves the native interaction boundary.

### Streaming requirements

The native manual transition in `train_setup/teleportplayer.sf` and the ferry
workflow demonstrate that safe long-distance movement requires more than an
XYZ coordinate. The game force-loads the destination and neighboring world
levels, fades the screen, disables player/vehicle control, teleports to an
authored locator, waits for full loading, repeats or settles placement after
collision is available, restores control, fades in, and releases forced tiles.

The extension must follow that ownership sequence and must not assume that a
global map pin's world level owns the destination collision.

## Approaches Considered

### 1. Synthetic native fast-travel doors for every destination

Add game-data definitions for new `FastTravel_*` gizmos and doors, then route
them through `DoFastTravelDoor`.

**Advantages:** Maximum reuse of the train-style destination abstraction.  
**Disadvantages:** Requires invasive archive/data modification, new placed
objects in many tiles, compatibility management outside the DLL proxy, and
still requires safe locator authoring. Dynamic registration from the proxy has
not been verified.

**Decision:** Rejected.

### 2. Native map integration with a validated destination registry

Extend map selection for the three new pin types, reuse native confirmation and
eligibility services, then execute a small custom transition controller built
from verified native fade, streaming, and teleport calls. Each destination has
hand-verified metadata.

**Advantages:** Preserves the player-facing native experience, fits the
existing proxy architecture, keeps train/ferry paths untouched, and permits
safe per-destination arrival.  
**Disadvantages:** Requires version-specific hooks, complete destination
enumeration, careful co-op handling, and in-game validation of every locator.

**Decision:** Selected.

### 3. Teleport to selected map-pin coordinates

Use the pin transform with a fixed height or lateral offset.

**Advantages:** Smallest implementation.  
**Disadvantages:** Does not identify owning/adjacent stream tiles, cannot prove
collision or terrain safety, and is especially unsafe for rooftop helipads.

**Decision:** Rejected.

## Proposed Architecture

### Deterministic policy and destination state

Keep configuration interpretation, destination classification, construction
state evaluation, activity gating, transition state, and registry lookup in a
testable platform-neutral module. Windows/native operations remain in the hook
layer.

The registry entry for each extended destination contains at least:

- Stable map locator name/hash
- Destination kind: vehicle call-in, helipad, or disguise booth
- Authoritative save/job key and required completed value
- Owning world level
- Every adjacent world level required for safe collision/streaming
- Safe on-foot arrival locator and facing
- A second-player locator or a validated non-overlapping local offset

Do not ship until every constructed destination has a verified entry. Missing
metadata makes that pin ineligible and is a release blocker rather than a
reason to fall back to map coordinates.

### Map integration

Hook the verified native selection/controller seam rather than replacing the
map. When a pin is selected:

1. Immediately forward native `FastTravelTrain` and `FastTravelFerry` objects.
2. For other pins, classify only the three configured extended types.
3. Resolve the stable pin identity in the destination registry.
4. Evaluate configuration, construction, Red Brick, activity, and transition
   gates.
5. If eligible, expose the native fast-travel action and confirmation while
   preserving normal waypoint/map controls.
6. On confirmation, revalidate all gates and route the extended destination to
   the custom transition controller.

Preferred integration adapts the existing `FastTravelUI` and
`FastTravelSelected` event. If the native panel cannot accept a non-native pin
without replacing normal pin information, the acceptable fallback is to add
the existing native fast-travel action/prompt to that pin's native information
panel controller. A new menu, dialog style, or hotkey is not acceptable.

### Eligibility gates

An extended destination is eligible only when all conditions are true:

- `ExtendedFastTravel=true`
- The selected destination-type option is true
- The pin resolves to a complete validated registry entry
- The pin is active and the authoritative construction/activation save state
  is complete
- The native `CHEAT_FASTFAST_TRAVEL` query returns active
- The native fast-travel lock query reports no lock
- No extended transition is already pending or running
- No `CitySideMissions` controller has a current mission
- Neither player is in a Free Run, vehicle time trial, side mission, minigame,
  scripted sequence, cutscene, loading transition, or another state that owns
  player AI/control
- The map/controller is in the normal city free-roam context

The existing Free Run hooks already observe
`CitySideMissions::SetCurrent/ExitCurrent/CompleteCurrent`. Refactor that
observation into shared activity state so every current side mission blocks
extended travel, while retaining Free Run-specific timer classification and
behavior. Native story/activity locks remain the primary story gate; shared
side-mission state is defense in depth.

If the implementation cannot positively identify a normal free-roam state, it
must reject the request.

### Transition lifecycle

The transition controller is single-flight and scoped so every exit path
releases its owned locks and forced loads.

1. Revalidate destination, construction, Red Brick, activity, and native lock
   state immediately before beginning.
2. Capture the active player set and enough origin state to cancel before any
   teleport.
3. Close the map through the native path, acquire a transition/input guard, and
   fade out.
4. Force-load the destination and all registry-listed adjacent world levels.
5. Wait for full readiness with a finite timeout. A timeout before movement
   cancels at the origin, releases forced loads/guards, and fades back in.
6. After the destination is ready and hidden by the fade, remove each player
   from an ordinary free-roam vehicle using a verified native operation. The
   origin vehicle does not travel.
7. Teleport player one to the authored on-foot locator and player two to its
   separate authored/validated co-op placement. Clear incompatible movement
   velocity through a verified native call if required.
8. Allow the native collision/streaming settle boundary, then reapply the
   authored placement if the verified native pattern requires it.
9. Restore player AI/control, fade in, release transition guards, and stop
   force-loading temporary world levels.

Activity state changing before step 6 cancels the transition. After movement,
cleanup must complete and leave the players at the destination; it must never
attempt an unstreamed rollback across the city.

### Destination-specific arrival rules

- **Vehicle Call-In Point:** Use the on-foot control-panel/interaction-side
  locator, not `VD_Loc` if that locator represents the vehicle delivery pad.
- **Helipad:** Use an authored ground/roof walking locator next to the control
  panel. Never use the helicopter landing center or a crash-mat locator.
- **Disguise Booth:** Use the placed booth's verified `DisguiseBooth_Out`
  locator or an equivalent native exit locator. Do not enter the booth or open
  `DisguiseBoothCharacterWheel`.

### Co-op behavior

Fast travel moves both active local players, matching the ownership model of a
world transition. The request is blocked if either player is in an ineligible
activity. Both arrive on foot with collision-safe separation and retained
character/disguise state. Closing or confirming the map from one player's
context must not leave the other player behind in an unloaded origin tile.

### Hook lifecycle and compatibility

Use the existing two-phase MinHook transaction: prepare all hooks, enable them
only after every creation succeeds, and remove/reset them during the shared
teardown path. Exact Win64 function signatures and hook ordering must be
proved with disassembly and recorded beside the RVAs.

Native train/ferry paths must call the original functions without mutating
event data or transition state. A hook or registry initialization failure must
disable Extended Fast Travel cleanly rather than preventing DLL startup or
affecting existing mouse/camera features.

## Documentation and Code-Comment Standard

Add `docs/extended-fast-travel.md` during implementation. It must record:

- Executable version and checksum
- Every verified RVA and ABI signature
- Native scripts/assets used as evidence
- Complete destination registry and construction-state source
- Safe locator and world-level evidence for every destination
- Activity gates and their ownership
- Transition ordering and cleanup invariants
- Known limitations and retest requirements for another executable build

Update `README.md`, `lcu.ini`, and generated configuration documentation with
the four options and the Super Fast Travel requirement.

All new code must contain valuable comments at reverse-engineered boundaries,
ABI declarations, ordering-sensitive hooks, streaming ownership, co-op
placement, and non-obvious safety decisions. Comments must explain evidence,
invariants, or why an order/choice matters; comments that merely restate a line
of code do not satisfy the project standard.

## Verification Strategy

### Automated tests

- Settings defaults and boolean parsing for all four keys
- Master/type option combinations
- Destination-kind and stable-pin classification
- Construction-state evaluation, including each booth's `nState == 1`
- Rejection of unknown, inactive, incomplete, or missing-metadata pins
- Native Red Brick and fast-travel-lock gate behavior through injectable
  adapters
- General side-mission activity tracking for one and two controllers
- Transition single-flight, cancellation, timeout, and cleanup state
- Co-op destination placement selection
- Hook ABI forwarding and proof that train/ferry inputs call originals without
  extension side effects
- Hook creation/enable rollback and DLL teardown
- Native hook creation against an inert mapping of the supported executable

### In-game matrix

- Every constructed Vehicle Call-In Point
- Every constructed helipad
- All 17 constructed Disguise Booths
- Representative unconstructed locations from every type
- Super Fast Travel unowned, owned-but-disabled, and enabled
- Master disabled and each type independently disabled
- Native train travel before and after enabling the extension
- All three native ferry routes in both directions
- Story mission, Free Run, vehicle time trial, side activity, cutscene, and
  loading-transition rejection
- Starting on foot and in an ordinary free-roam vehicle
- One-player and two-player travel, including split-screen separation
- Same-tile, adjacent-tile, cross-city, Prison Island, Space Centre, and Liberty
  Island destinations
- Repeated travel, rapid confirmation attempts, and map cancellation
- F8 mouse toggle, modal scanners, disguise wheel, camera recovery, focus loss,
  ferry travel, and existing Free Run timer behavior after a transition

Source and destination hashes of the release DLL must match after local
deployment, following the repository's normal deployment procedure.

## Builder Discretion

The implementer may choose class/file names, internal container types, and the
exact finite streaming timeout based on existing project conventions. Those
choices must preserve the fail-closed behavior, deterministic test seams, and
cleanup guarantees above. Runtime diagnostic logging may be added during
destination enumeration, but release logging must remain quiet unless an
eligibility or transition failure needs diagnosis.

