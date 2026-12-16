# Extended Fast Travel Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add native-map fast travel to constructed Vehicle Call-In Points, helipads, and Disguise Booths while preserving native train/ferry travel and placing both players safely on foot.

**Architecture:** A deterministic destination catalog, eligibility policy, shared side-mission registry, and asynchronous transition state machine remain independently testable. A version-specific optional hook module adapts verified map, Red Brick, lock, streaming, fade, player, and locator functions; it immediately forwards native train/ferry selections and disables only Extended Fast Travel if its own hooks cannot be installed.

**Tech Stack:** C++17, Win64 ABI, Win32, MinHook, mINI, MSVC/v145, PowerShell build/test scripts

**Spec:** `docs/superpowers/specs/2026-12-16-extended-fast-travel-design.md`

## Global Constraints

- Support only `LEGOLCUR_DX11.exe` version `1.0.0.15609011`, SHA-256 `624FED07274BBD105D1D571ECB97A290DF6F6F0AFF76898C516890DA6D136F76`.
- Preserve native `FastTravelTrain` and `FastTravelFerry` event data, eligibility, UI, animations, streaming, and arrival behavior exactly.
- Require the native `CHEAT_FASTFAST_TRAVEL` active-state query and native fast-travel lock query; never infer or patch either state.
- Never use a map pin's raw coordinates as an arrival target; every extended destination needs verified stream levels and authored on-foot locators.
- Reject travel unless normal city free roam, construction, activity, player, and transition states are positively known to be safe.
- Move both active local players and leave ordinary origin vehicles behind.
- Use tabs, Allman braces, existing naming conventions, focused files, and exact verified Win64 signatures.
- Add valuable comments that explain reverse-engineering evidence, ABI requirements, ordering, ownership, cleanup, or non-obvious safety decisions.
- Do not add dependencies, game-data archive modifications, menus, hotkeys, crash-mat destinations, or a ferry configuration option.
- Generated analysis artifacts remain under `Release/obj/` and are never committed.

## Review Focus

- A pin with a known category but an unknown, duplicate, inactive, or incomplete destination identity must remain native/ineligible; Task 4 adds catalog and policy cases for all four inputs.
- Construction, Red Brick, native-lock, player, or activity state may change between showing the prompt and confirming it; Task 6 revalidates every gate at confirmation and tests each changed input.
- One player may be free while the second is in an activity or would overlap at arrival; Tasks 3–5 test two-controller activity and distinct co-op placement.
- A destination may partially load, time out, or change activity state before movement; Task 5 tests cancellation, one-shot cleanup, and the prohibition on cross-city rollback after movement.
- Optional hook creation/enabling may fail after core camera hooks are active, and native train/ferry events may pass through the same seam; Tasks 6–7 test local rollback without breaking DLL startup and byte-for-byte forwarding behavior.

---

## File Structure

| File | Responsibility |
|---|---|
| `src/game/SideMissionActivityState.*` | Allocation-free registry of every active per-player side-mission controller and Free Run classification |
| `src/game/ExtendedFastTravelState.*` | Destination types, catalog records, lookup, settings/type policy, and fail-closed eligibility |
| `src/game/ExtendedFastTravelTransition.*` | Deterministic single-flight asynchronous transition phases and one-shot native action requests |
| `src/game/ExtendedFastTravelHooks.*` | Supported-build RVAs, exact ABI adapters, map/event detours, native state reads, transition execution, and optional hook lifecycle |
| `src/tests/SideMissionActivityStateTests.cpp` | General side-mission and Free Run registry behavior |
| `src/tests/ExtendedFastTravelStateTests.cpp` | Catalog integrity, configuration combinations, and every eligibility veto |
| `src/tests/ExtendedFastTravelTransitionTests.cpp` | Transition order, timeout, cancellation, reentrancy, and cleanup |
| `src/tests/ExtendedFastTravelHooksTests.cpp` | ABI forwarding, native pass-through, confirmation revalidation, operation ordering, and optional hook rollback |
| `src/tests/ExtendedFastTravelNativeTests.cpp` | MinHook trampoline creation against an inert mapping of the supported executable |
| `docs/extended-fast-travel.md` | Complete reverse-engineering record, destination inventory, RVAs/signatures, and verification results |

### Task 1: Complete the native-interface and destination research gate

**Files:**
- Create: `docs/extended-fast-travel.md`
- Reference: `docs/superpowers/specs/2026-12-16-extended-fast-travel-design.md`
- Reference: supported `LEGOLCUR_DX11.exe` and read-only `GAME*.DAT` extraction under `Release/obj/`

**Interfaces:**
- Consumes: approved behavioral and safety constraints from the spec
- Produces: exact native RVAs/signatures/data fields, native hook count, complete destination rows, and verified arrival/stream metadata consumed by Tasks 4 and 6

- [ ] **Step 1: Verify the executable before deriving any address**

Run:

```powershell
Get-Item 'D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover\LEGOLCUR_DX11.exe' |
	Select-Object FullName,Length,@{Name='Version';Expression={$_.VersionInfo.FileVersion}}
Get-FileHash 'D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover\LEGOLCUR_DX11.exe' -Algorithm SHA256
```

Expected: version `1.0.0.15609011` and the Global Constraints hash. Stop if either differs.

- [ ] **Step 2: Record the already-proved fast-travel seams**

Create `docs/extended-fast-travel.md` with executable identity and disassembly evidence for:

- fast-travel pin filter RVA `0x231950`, including the only recognized hashes `FastTravelTrain` and `FastTravelFerry`;
- selection/event dispatch around RVA `0x229900`;
- `FASTTRAVEL_HERE` prompt path around RVA `0x25AC17`;
- `CHEAT_FASTFAST_TRAVEL` query RVA `0x7EFB40` and its exact argument type;
- native lock query RVA `0x2294C0`;
- the known script evidence listed in the spec.

For every entry include function start RVA, exact Win64 signature, register/field evidence, callers, return meaning, and the reason it is safe to hook or call.

- [ ] **Step 3: Trace the remaining native interfaces without product writes**

Use `dumpbin /DISASM`, RTTI/string xrefs, and read-only runtime diagnostics to identify and document exact interfaces for:

- selected map pin category and stable locator identity;
- showing/confirming the native fast-travel action without losing waypoint behavior;
- normal-city/free-roam and active-player queries;
- native map close, input/AI guard, fade-out/fade-in state, and a per-frame update seam;
- job/save integer lookup and map-pin active state;
- WorldLevel lookup, `ForceLoad`, and fully-loaded state;
- Locator lookup, direction, and transform;
- vehicle exit/detach, character teleport, velocity reset if required, and both local player contexts.

Record rejected candidates as well as selected functions so later work does not repeat speculative offsets. Do not continue to Task 2 until every selected function has a verified signature and ownership rule.

- [ ] **Step 4: Enumerate every extended destination**

Build tables for all Vehicle Call-In Points, all nine real helipads, and all 17 Disguise Booths. Every row must contain:

```text
pin name/hash | kind | authoritative save/job key | completed value |
owning WorldLevel | required adjacent WorldLevels |
player-one locator/facing | player-two locator/facing | evidence
```

Use `DisguiseBooth_Out` only after verifying each placed instance resolves outside collision. For Vehicle Call-In Points use the control-panel side, not a vehicle delivery locator. For helipads use a walking/control-panel locator, never the aerial center or a crash mat.

- [ ] **Step 5: Validate destination completeness in game**

With a diagnostic-only local build or debugger, inspect at least one unloaded destination of each type, both island and mainland booths, every helipad, and every Vehicle Call-In Point. Confirm each row's save state, pin identity, stream levels, locator, facing, collision clearance, and two-player separation. Remove diagnostic hooks/logging after recording the evidence.

Expected: no missing row, unresolved locator, raw-coordinate fallback, duplicate pin hash, or unverified adjacency. Any such result blocks implementation.

- [ ] **Step 6: Verify the research document is complete**

Run:

```powershell
rg -n "TBD|TODO|unknown|guess" docs/extended-fast-travel.md
git add --intent-to-add -- docs/extended-fast-travel.md
git diff --check -- docs/extended-fast-travel.md
```

Expected: `rg` has no unresolved implementation dependency; `git diff --check` exits successfully.

- [ ] **Step 7: Commit the research gate**

```powershell
git add -- docs/extended-fast-travel.md
git commit -m "Document extended fast travel internals"
```

### Task 2: Add configuration and generated INI coverage

**Files:**
- Modify: `src/config/Settings.h`
- Modify: `src/config/Settings.cpp`
- Modify: `src/tests/SettingsTests.cpp`
- Modify: `src/game/dllmain.cpp`
- Modify: `src/tests/HookStartupTests.cpp`

**Interfaces:**
- Consumes: existing `lcu_config::LoadSettings(const mINI::INIStructure&)`
- Produces: `Settings::{extendedFastTravel,fastTravelToVehicleCallIns,fastTravelToHelipads,fastTravelToDisguiseBooths}` as four `bool` fields

- [ ] **Step 1: Write failing settings tests**

Add assertions equivalent to:

```cpp
const Settings defaults = LoadSettings({});
Check(!defaults.extendedFastTravel, "extended fast travel is opt-in");
Check(defaults.fastTravelToVehicleCallIns, "call-in destinations default on");
Check(defaults.fastTravelToHelipads, "helipad destinations default on");
Check(defaults.fastTravelToDisguiseBooths, "booth destinations default on");

mINI::INIStructure ini;
ini["fasttravel"]["ExtendedFastTravel"] = "true";
ini["fasttravel"]["FastTravelToVehicleCallIns"] = "false";
ini["fasttravel"]["FastTravelToHelipads"] = "0";
ini["fasttravel"]["FastTravelToDisguiseBooths"] = "1";
const Settings configured = LoadSettings(ini);
Check(configured.extendedFastTravel, "master switch parses true");
Check(!configured.fastTravelToVehicleCallIns, "call-in switch parses false");
Check(!configured.fastTravelToHelipads, "helipad switch parses zero");
Check(configured.fastTravelToDisguiseBooths, "booth switch parses one");
```

Also assert invalid values use each field's documented default.

- [ ] **Step 2: Run the settings test to verify RED**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/mini src\tests\SettingsTests.cpp src\config\Settings.cpp /Fe:Release\obj\SettingsTests.exe
```

Expected: compilation fails because the four fields do not exist.

- [ ] **Step 3: Add the four settings fields and parsing**

In `Settings.h`, add the four exact fields with defaults `false, true, true, true`. In `LoadSettings`, read section `[fasttravel]` through the existing `ReadBool` helper and use the current field value as fallback.

- [ ] **Step 4: Run the settings test to verify GREEN**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/mini src\tests\SettingsTests.cpp src\config\Settings.cpp /Fe:Release\obj\SettingsTests.exe
.\Release\obj\SettingsTests.exe
```

Expected: `SettingsTests passed`.

- [ ] **Step 5: Add failing first-launch/upgrade template assertions**

Extend `HookStartupTests.cpp` to assert the generated INI contains all four exact keys and values. Add an upgrade fixture containing every existing section except `[fasttravel]`, invoke `AppendMissingConfigSections`, and assert the original text remains while `[fasttravel]` is appended once.

- [ ] **Step 6: Add `FastTravelConfigTemplate` and append logic**

In `dllmain.cpp`, add the documented section text from the spec, include it in new-file creation, and append it only when the entire section is absent. Do not rewrite existing keys or add a ferry key.

- [ ] **Step 7: Run startup tests**

Run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\Test-HookStartup.ps1
```

Expected: every child scenario passes and generated/legacy INI checks include `[fasttravel]` exactly once.

- [ ] **Step 8: Commit configuration**

```powershell
git add -- src/config/Settings.h src/config/Settings.cpp src/tests/SettingsTests.cpp src/game/dllmain.cpp src/tests/HookStartupTests.cpp
git commit -m "Configure extended fast travel"
```

### Task 3: Generalize shared side-mission activity state

**Files:**
- Create: `src/game/SideMissionActivityState.h`
- Create: `src/game/SideMissionActivityState.cpp`
- Create: `src/tests/SideMissionActivityStateTests.cpp`
- Modify: `src/game/FreeRunTimerState.h`
- Modify: `src/game/FreeRunTimerState.cpp`
- Modify: `src/game/FreeRunTimerHooks.h`
- Modify: `src/game/FreeRunTimerHooks.cpp`
- Modify: `src/tests/FreeRunTimerStateTests.cpp`
- Modify: `src/tests/FreeRunTimerHooksTests.cpp`

**Interfaces:**
- Consumes: native `CitySideMissions::SetCurrent/ExitCurrent/CompleteCurrent` calls already hooked by `lcu_free_run`
- Produces: `side_mission::ActivityState::{SetCurrent,ClearCurrent,IsAnyActive,IsFreeRunActive,Clear}` and `lcu_free_run::IsAnySideMissionActive() noexcept`

- [ ] **Step 1: Write the failing activity-state test**

Define the required interface in the test:

```cpp
// Required public signatures:
// bool SetCurrent(std::uintptr_t controller, const char* missionName);
// bool ClearCurrent(std::uintptr_t controller);
// bool IsAnyActive() const;
// bool IsFreeRunActive() const;
// void Clear();
side_mission::ActivityState state;
Check(state.SetCurrent(0x1000, "NY_DT_1924_Parkour"), "records player one");
Check(state.IsAnyActive(), "Free Run is an active side mission");
Check(state.IsFreeRunActive(), "Parkour suffix classifies Free Run");
Check(state.SetCurrent(0x2000, "NY_CT_1717_TimeTrial"), "records player two");
Check(state.IsFreeRunActive(), "player one keeps Free Run classification");
Check(state.ClearCurrent(0x1000), "clears only player one");
Check(state.IsAnyActive() && !state.IsFreeRunActive(), "time trial still blocks travel");
```

Also cover null controller/name, controller reuse, duplicate callbacks, two-player teardown, four-slot transition overlap, capacity overflow failing closed for `IsAnyActive`, and `Clear` recovery.

- [ ] **Step 2: Compile to verify RED**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX src\tests\SideMissionActivityStateTests.cpp src\game\SideMissionActivityState.cpp /Fe:Release\obj\SideMissionActivityStateTests.exe
```

Expected: compilation fails because the new files/interface do not exist.

- [ ] **Step 3: Implement `side_mission::ActivityState`**

Use an allocation-free array of four atomic controller slots plus Free Run classification publication. `SetCurrent` replaces a reused controller's classification; `_Parkour` is the complete suffix. If capacity is exceeded, publish an overflow flag that keeps `IsAnyActive()` true until `Clear()` so fast travel fails closed. `IsFreeRunActive()` must retain the existing timer's fail-open behavior for unknown overflow entries.

- [ ] **Step 4: Run the activity test to verify GREEN**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX src\tests\SideMissionActivityStateTests.cpp src\game\SideMissionActivityState.cpp /Fe:Release\obj\SideMissionActivityStateTests.exe
.\Release\obj\SideMissionActivityStateTests.exe
```

Expected: `SideMissionActivityStateTests passed`.

- [ ] **Step 5: Write failing Free Run integration assertions**

Refactor `FreeRunTimerStateTests.cpp` to construct `TimerState(float, const side_mission::ActivityState&)`; drive mission changes through `ActivityState`. In `FreeRunTimerHooksTests.cpp`, assert a `*_TimeTrial` makes `lcu_free_run::IsAnySideMissionActive()` true while timer durations remain native, and exit/completion clears the shared state.

- [ ] **Step 6: Refactor Free Run state and detours to the shared registry**

Remove controller storage and `SetCurrent/ClearCurrent` from `TimerState`; make `IsActive()` consult `ActivityState::IsFreeRunActive()`. In each existing side-mission detour preserve current original-call ordering, then publish/clear the shared state. Expose only the read-only `IsAnySideMissionActive() noexcept` hook-layer query.

- [ ] **Step 7: Run all affected tests**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX src\tests\FreeRunTimerStateTests.cpp src\game\FreeRunTimerState.cpp src\game\SideMissionActivityState.cpp /Fe:Release\obj\FreeRunTimerStateTests.exe
.\Release\obj\FreeRunTimerStateTests.exe
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/minhook src\tests\FreeRunTimerHooksTests.cpp src\game\FreeRunTimerState.cpp src\game\SideMissionActivityState.cpp /Fe:Release\obj\FreeRunTimerHooksTests.exe
.\Release\obj\FreeRunTimerHooksTests.exe
```

Expected: both tests pass, including unlimited Free Run behavior and non-Free-Run activity publication.

- [ ] **Step 8: Commit shared activity state**

```powershell
git add -- src/game/SideMissionActivityState.h src/game/SideMissionActivityState.cpp src/tests/SideMissionActivityStateTests.cpp src/game/FreeRunTimerState.h src/game/FreeRunTimerState.cpp src/game/FreeRunTimerHooks.h src/game/FreeRunTimerHooks.cpp src/tests/FreeRunTimerStateTests.cpp src/tests/FreeRunTimerHooksTests.cpp
git commit -m "Track active side missions"
```

### Task 4: Implement destination catalog and fail-closed eligibility

**Files:**
- Create: `src/game/ExtendedFastTravelState.h`
- Create: `src/game/ExtendedFastTravelState.cpp`
- Create: `src/tests/ExtendedFastTravelStateTests.cpp`
- Reference: `docs/extended-fast-travel.md`

**Interfaces:**
- Consumes: four `lcu_config::Settings` fields and the complete Task 1 destination table
- Produces: `DestinationKind`, `DestinationDefinition`, `FindDestination(std::uint32_t)`, `EligibilityContext`, `IneligibilityReason`, and `CheckEligibility(...)`

- [ ] **Step 1: Write failing catalog-integrity tests**

Require these exact definitions in `namespace extended_fast_travel`:

```cpp
enum class DestinationKind { VehicleCallIn, Helipad, DisguiseBooth };

struct DestinationDefinition
{
	std::uint32_t pinHash;
	const char* pinName;
	DestinationKind kind;
	const char* statePath;
	int completedState;
	std::array<const char*, 4> streamLevels;
	std::size_t streamLevelCount;
	const char* playerOneLocator;
	const char* playerTwoLocator;
};

const DestinationDefinition* FindDestination(std::uint32_t pinHash);
const DestinationDefinition* Destinations();
std::size_t DestinationCount();
```

Assert the exact Task 1 counts per kind, all 17 booth names/save paths and `completedState == 1`, every documented Vehicle Call-In/helipad state, unique nonzero hashes, nonempty primary level/locators, valid stream counts, and distinct co-op locator or placement metadata. Assert zero and unknown hashes do not resolve.

- [ ] **Step 2: Compile to verify RED**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/mini src\tests\ExtendedFastTravelStateTests.cpp src\game\ExtendedFastTravelState.cpp src\config\Settings.cpp /Fe:Release\obj\ExtendedFastTravelStateTests.exe
```

Expected: compilation fails because the state module does not exist.

- [ ] **Step 3: Add the catalog from the verified research table**

Implement a read-only compile-time catalog. Use the game's verified hash routine/seed recorded in Task 1; do not invent IDs or hash at runtime in a detour. `Destinations` and `DestinationCount` expose read-only test iteration. `FindDestination` returns `nullptr` for unknown input; catalog-integrity tests prevent ambiguous duplicate hashes from shipping.

- [ ] **Step 4: Write failing eligibility-policy tests**

Add:

```cpp
struct EligibilityContext
{
	bool pinActive;
	bool constructed;
	bool redBrickActive;
	bool nativeLocked;
	bool transitionBusy;
	bool sideMissionActive;
	bool normalFreeRoam;
	bool playersEligible;
};

enum class IneligibilityReason
{
	Eligible, FeatureDisabled, TypeDisabled, UnknownDestination, PinInactive,
	NotConstructed, RedBrickInactive, NativeLocked, TransitionBusy,
	SideMissionActive, NotFreeRoam, PlayerIneligible
};

IneligibilityReason CheckEligibility(const lcu_config::Settings& settings,
	const DestinationDefinition* destination, const EligibilityContext& context);
```

Assert one baseline eligible case and one assertion for every reason, including
each type switch independently and proof that no type switch can override a
disabled master switch. Assert an unknown destination is rejected even if every
boolean is favorable and an inactive pin is rejected even if its save state
says complete.

- [ ] **Step 5: Implement the policy in documented priority order**

Return the first reason in the enum's listed safety order. The hook layer uses the reason only for diagnostics; no reason may override another veto.

- [ ] **Step 6: Run state tests to verify GREEN**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/mini src\tests\ExtendedFastTravelStateTests.cpp src\game\ExtendedFastTravelState.cpp src\config\Settings.cpp /Fe:Release\obj\ExtendedFastTravelStateTests.exe
.\Release\obj\ExtendedFastTravelStateTests.exe
```

Expected: `ExtendedFastTravelStateTests passed`.

- [ ] **Step 7: Commit destination policy**

```powershell
git add -- src/game/ExtendedFastTravelState.h src/game/ExtendedFastTravelState.cpp src/tests/ExtendedFastTravelStateTests.cpp
git commit -m "Model extended fast travel destinations"
```

### Task 5: Implement the asynchronous transition state machine

**Files:**
- Create: `src/game/ExtendedFastTravelTransition.h`
- Create: `src/game/ExtendedFastTravelTransition.cpp`
- Create: `src/tests/ExtendedFastTravelTransitionTests.cpp`

**Interfaces:**
- Consumes: stable `DestinationDefinition*` from Task 4 and monotonic millisecond timestamps
- Produces: `TransitionState::{Begin,Update,IsBusy,HasMoved,Destination,Reset}`, `TransitionSignals`, and bitmask `TransitionAction`

- [ ] **Step 1: Write failing happy-path and reentrancy tests**

Define:

```cpp
enum class TransitionAction : std::uint32_t
{
	None = 0,
	CloseMapAndFadeOut = 1u << 0,
	ForceLoadLevels = 1u << 1,
	MovePlayers = 1u << 2,
	BeginFadeIn = 1u << 3,
	ReleaseResources = 1u << 4,
	CancelAtOrigin = 1u << 5
};

struct TransitionSignals
{
	std::uint64_t nowMilliseconds;
	bool fadeOutComplete;
	bool allLevelsLoaded;
	bool settleComplete;
	bool fadeInComplete;
	bool cancelBeforeMove;
};

class TransitionState
{
public:
	TransitionAction Begin(const DestinationDefinition* destination,
		std::uint64_t nowMilliseconds, std::uint64_t timeoutMilliseconds);
	TransitionAction Update(const TransitionSignals& signals);
	bool IsBusy() const;
	bool HasMoved() const;
	const DestinationDefinition* Destination() const;
	void Reset();
};
```

Assert `Begin(destination, now, timeout)` emits only
`CloseMapAndFadeOut|ForceLoadLevels`, a second Begin emits `None`, load readiness
cannot move before fade-out, ready+faded emits `MovePlayers` exactly once,
settle emits `BeginFadeIn`, and fade-in completion emits `ReleaseResources` and
returns to idle.

- [ ] **Step 2: Compile to verify RED**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX src\tests\ExtendedFastTravelTransitionTests.cpp src\game\ExtendedFastTravelTransition.cpp /Fe:Release\obj\ExtendedFastTravelTransitionTests.exe
```

Expected: compilation fails because the transition module does not exist.

- [ ] **Step 3: Implement the minimum deterministic phase machine**

Store only the destination pointer, current phase, load deadline, and whether movement occurred. Bitwise operators for `TransitionAction` must be explicit and warning-clean. An action is emitted once at its phase boundary.

- [ ] **Step 4: Add timeout and cancellation tests from Review Focus**

Assert:

- timeout before movement emits `CancelAtOrigin|BeginFadeIn|ReleaseResources` once;
- `cancelBeforeMove` does the same even if only some levels loaded;
- activity cancellation after `MovePlayers` does not emit `CancelAtOrigin` and cleanup continues at the destination;
- stale/out-of-order signals cannot skip fade-out, movement, settle, or fade-in;
- `Reset` is idempotent and leaves no destination/busy state.

- [ ] **Step 5: Implement cancellation and one-shot cleanup**

Use the finite timeout supplied by the native layer. Never store native pointers other than the immutable catalog record and never initiate a cross-city rollback after `HasMoved()` becomes true.

- [ ] **Step 6: Run transition tests to verify GREEN**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX src\tests\ExtendedFastTravelTransitionTests.cpp src\game\ExtendedFastTravelTransition.cpp /Fe:Release\obj\ExtendedFastTravelTransitionTests.exe
.\Release\obj\ExtendedFastTravelTransitionTests.exe
```

Expected: `ExtendedFastTravelTransitionTests passed`.

- [ ] **Step 7: Commit transition state**

```powershell
git add -- src/game/ExtendedFastTravelTransition.h src/game/ExtendedFastTravelTransition.cpp src/tests/ExtendedFastTravelTransitionTests.cpp
git commit -m "Model extended fast travel transitions"
```

### Task 6: Add optional native map and transition hooks

**Files:**
- Create: `src/game/ExtendedFastTravelHooks.h`
- Create: `src/game/ExtendedFastTravelHooks.cpp`
- Create: `src/tests/ExtendedFastTravelHooksTests.cpp`
- Reference: `docs/extended-fast-travel.md`

**Interfaces:**
- Consumes: `lcu_config::Settings`, Task 3 `lcu_free_run::IsAnySideMissionActive`, Task 4 catalog/policy, Task 5 transition actions, and every verified Task 1 ABI
- Produces: `lcu_extended_fast_travel::{PrepareHooks,EnableHooks,ReleaseHooks,IsAvailable,NativeHookCount}`

- [ ] **Step 1: Write failing hook-registration tests**

Compile the production `.cpp` into the test translation unit, following
`FreeRunTimerHooksTests.cpp`. Require:

```cpp
namespace lcu_extended_fast_travel
{
	void PrepareHooks(std::uintptr_t moduleBase,
		const lcu_config::Settings& settings) noexcept;
	void EnableHooks() noexcept;
	void ReleaseHooks() noexcept;
	bool IsAvailable() noexcept;
	std::size_t NativeHookCount() noexcept;
}
```

Assert disabled settings create no hooks. Enabled settings create exactly
`NativeHookCount()` targets at the RVAs documented in Task 1 and enable them in
creation order.

- [ ] **Step 2: Compile to verify RED**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/minhook /Isrc/third_party/mini src\tests\ExtendedFastTravelHooksTests.cpp src\game\ExtendedFastTravelState.cpp src\game\ExtendedFastTravelTransition.cpp src\game\SideMissionActivityState.cpp src\config\Settings.cpp /Fe:Release\obj\ExtendedFastTravelHooksTests.exe
```

Expected: compilation fails because the hook module does not exist.

- [ ] **Step 3: Implement optional prepare/enable/teardown ownership**

Use the verified signatures and RVAs from Task 1. `PrepareHooks` and
`EnableHooks` own their partial rollback with `MH_DisableHook`/`MH_RemoveHook`:
any extension failure leaves `IsAvailable()==false`, no enabled extension
target, and no error returned to core DLL startup. `ReleaseHooks` runs after
global MinHook uninitialization, clears native pointers/state, and is
idempotent. Comment why optional failure must not disable mouse-camera hooks.

- [ ] **Step 4: Write native pass-through and prompt tests**

Inject fake native callbacks and assert:

- `FastTravelTrain` and `FastTravelFerry` inputs call originals with identical
  object/event pointers and never touch policy/transition state;
- unknown and disabled extended pins retain native panel/waypoint behavior;
- an eligible call-in, helipad, and booth expose the native fast-travel action;
- showing the prompt performs no streaming, player, or save mutation.

- [ ] **Step 5: Implement selection classification and native UI adaptation**

Read only verified pin fields/functions. Keep event data alive according to
the documented native ownership. Route only catalog matches through
`CheckEligibility`; immediately forward every native train/ferry input.

- [ ] **Step 6: Write confirmation revalidation tests**

Start with an eligible prompt, then independently change constructed state,
pin active state, Red Brick state, native lock, side-mission state,
normal-free-roam state, player eligibility, and busy state before confirmation.
Each confirmation must call no fade/load/teleport function and preserve native
map cancellation. A fully unchanged context must capture the exact active
player set and ordinary-vehicle origin state before calling
`TransitionState::Begin`; later frames must not silently substitute a different
player context.

- [ ] **Step 7: Implement authoritative state adapters and confirmation**

Call the native job/save, pin-active, Red Brick, lock, map/free-roam, and player
queries documented in Task 1 at both prompt and confirmation. Never cache a
positive result across confirmation.

- [ ] **Step 8: Write transition-operation ordering tests**

Drive the verified per-frame detour with fake native operations and assert:

1. native update runs in documented order;
2. map close/input guard/fade and ForceLoad occur once;
3. partial load never exits a vehicle or teleports;
4. after full load, both ordinary vehicles are exited and both players use
   their distinct authored locators without replacing their character or
   disguise state;
5. settle/reapply, AI/control restoration, fade-in, and ForceLoad(false) occur
   in documented order;
6. timeout/cancel restores origin control, fades in, and releases each forced
   level without teleport;
7. a post-move cancellation completes destination cleanup without rollback;
8. booth arrival never invokes the booth interaction/character wheel, and
   call-in/helipad arrival never requests a vehicle;
9. activity, native-lock, or captured-player invalidation while loading cancels
   before movement, and failed WorldLevel/locator resolution releases every
   resource already acquired.

- [ ] **Step 9: Implement native transition action execution**

Translate Task 5 action bits into the verified Task 1 calls. Track every guard
and forced WorldLevel in scoped module state so partial failure releases only
resources owned by this transition. Resolve locators before movement; a missing
player-two locator cancels before movement rather than overlapping players.
Capture the active player handles and their ordinary-vehicle origin state at
confirmation, retain character/disguise identity, and revalidate activity,
native lock, and captured-player validity on each update before movement.

- [ ] **Step 10: Run hook behavior tests**

Run:

```powershell
cl /nologo /std:c++17 /EHsc /W4 /WX /Isrc/third_party/minhook /Isrc/third_party/mini src\tests\ExtendedFastTravelHooksTests.cpp src\game\ExtendedFastTravelState.cpp src\game\ExtendedFastTravelTransition.cpp src\game\SideMissionActivityState.cpp src\config\Settings.cpp /Fe:Release\obj\ExtendedFastTravelHooksTests.exe
.\Release\obj\ExtendedFastTravelHooksTests.exe
```

Expected: `ExtendedFastTravelHooksTests passed`.

- [ ] **Step 11: Commit native hooks**

```powershell
git add -- src/game/ExtendedFastTravelHooks.h src/game/ExtendedFastTravelHooks.cpp src/tests/ExtendedFastTravelHooksTests.cpp
git commit -m "Hook extended fast travel"
```

### Task 7: Integrate build, Visual Studio, and startup rollback

**Files:**
- Create: `src/tests/ExtendedFastTravelNativeTests.cpp`
- Modify: `src/game/dllmain.cpp`
- Modify: `src/tests/HookStartupTests.cpp`
- Modify: `scripts/Test-HookStartup.ps1`
- Modify: `scripts/Build-Release.ps1`
- Modify: `lcu_mouse.vcxproj`
- Modify: `lcu_mouse.vcxproj.filters`

**Interfaces:**
- Consumes: Tasks 2–6 production/test modules
- Produces: normal DLL startup, optional extension availability, complete standalone/native test execution, and Visual Studio source registration

- [ ] **Step 1: Write the inert-image native hook test**

Mirror `FreeRunTimerNativeTests.cpp`: accept one executable path, load it with
`DONT_RESOLVE_DLL_REFERENCES`, initialize MinHook, call extension
`PrepareHooks`/`EnableHooks` with enabled settings, verify `IsAvailable`,
uninitialize MinHook, release module state, and unload the image. Success prints
`ExtendedFastTravelNativeTests passed`.

- [ ] **Step 2: Register every new source/header/test in project and build scripts**

Add production files to `ClCompile`/`ClInclude`, tests to `None`, and matching
filters. Add warning-as-error standalone commands for the three deterministic
tests and hook behavior test. Add object/link steps for
`ExtendedFastTravelNativeTests` under `-GameFolder`.

- [ ] **Step 3: Write optional startup failure scenarios**

Extend `HookStartupTests.cpp`/`Test-HookStartup.ps1` with an enabled-config
success scenario plus one create-failure and one enable-failure child scenario
for every extension target. This exercises both empty and partial extension
rollback rather than only the first hook. Use a fixed fixture capacity of 32,
assert the research-proved count fits, and calculate the enabled scenario's
exact expectation as
`CoreHookCount + lcu_extended_fast_travel::NativeHookCount()`. Mock
`MH_DisableHook` and `MH_RemoveHook` and assert:

- core creation still completes before any enabling;
- extension success owns/enables its documented hooks;
- extension create/enable failure leaves the 11 core hooks active and attach
  successful;
- teardown clears extension transition/activity pointers;
- default `ExtendedFastTravel=false` creates no extension hooks.

- [ ] **Step 4: Run the release script to verify RED**

Run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\Build-Release.ps1 -SkipPackage -GameFolder 'D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover'
```

Expected: the new startup success scenario fails because `dllmain.cpp` has not
yet prepared, enabled, or released the extension module.

- [ ] **Step 5: Integrate optional hooks into DLL startup**

Include `ExtendedFastTravelHooks.h`. After all required hook creation succeeds,
call `PrepareHooks(moduleBase, configSettings)`; because it handles local
failure, continue core startup. After required hooks enable, call
`EnableHooks()`. After global `MH_Uninitialize`, call `ReleaseHooks()` before
clearing shared side-mission state. Preserve the existing fatal behavior only
for required/core rollback failure.

- [ ] **Step 6: Run startup and complete release tests**

Run the command from Step 3 again.

Expected: Release x64 builds; all settings, activity, state, transition, hook,
native-image, startup, camera, scanner, Free Run, minimap, disguise-wheel,
input, red-brick, and proxy tests pass.

- [ ] **Step 7: Commit integration**

```powershell
git add -- src/tests/ExtendedFastTravelNativeTests.cpp src/game/dllmain.cpp src/tests/HookStartupTests.cpp scripts/Test-HookStartup.ps1 scripts/Build-Release.ps1 lcu_mouse.vcxproj lcu_mouse.vcxproj.filters
git commit -m "Integrate extended fast travel"
```

### Task 8: Document, build, deploy, and perform in-game verification

**Files:**
- Modify: `docs/extended-fast-travel.md`
- Modify: `README.md`
- Modify: `docs/project-context.md`

**Interfaces:**
- Consumes: tested implementation and complete Task 1 evidence
- Produces: user/developer documentation, verified release DLL, local deployment, and recorded in-game results

- [ ] **Step 1: Complete user and developer documentation**

Document the four INI keys, opt-in default, Super Fast Travel requirement,
constructed-only behavior, outside-booth arrival, both-player travel, ordinary
vehicle handling, activity restrictions, and native train/ferry pass-through.
State that these are written to the generated/upgraded `lcu.ini`; do not add or
commit a machine-local configuration file.
Add the complete destination/RVA/ABI/streaming tables and every valuable safety
invariant required by the spec. Do not claim unperformed in-game coverage.

- [ ] **Step 2: Audit code comments and speculative behavior**

Run:

```powershell
rg -n "TODO|TBD|HACK|guess|reinterpret_cast|Rva|ForceLoad|Teleport|__fastcall" src/game/ExtendedFastTravel* src/game/SideMissionActivityState*
```

Inspect every result. Expected: no unresolved task; every RVA, ABI cast,
ordering-sensitive operation, load owner, and cleanup decision has an
evidence/invariant comment useful to a competent programmer.

- [ ] **Step 3: Run the final full build and tests**

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\Build-Release.ps1 -SkipPackage -GameFolder 'D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover'
git diff --check
```

Expected: all tests pass, `Release\steam_api64.dll` exists, and diff check is clean.

- [ ] **Step 4: Deploy only while the game is stopped**

Verify no game process is running, copy the release DLL, and compare hashes:

```powershell
$game = 'D:\Program Files (x86)\Steam\steamapps\common\LEGO City Undercover'
if (Get-Process LEGOLCUR_DX11 -ErrorAction SilentlyContinue) { throw 'Stop the game before deployment.' }
Copy-Item -LiteralPath 'Release\steam_api64.dll' -Destination (Join-Path $game 'steam_api64.dll') -Force
Get-FileHash 'Release\steam_api64.dll',(Join-Path $game 'steam_api64.dll') -Algorithm SHA256
```

Expected: source and destination SHA-256 values match.

- [ ] **Step 5: Execute the in-game acceptance matrix**

Record results in `docs/extended-fast-travel.md` for:

- every Vehicle Call-In Point, all nine helipads, and all 17 Disguise Booths;
- representative unconstructed pins;
- Red Brick unowned, disabled, and enabled;
- every configuration combination;
- story mission, Free Run, vehicle time trial, side activity, cutscene, and load
  rejection;
- on-foot/ordinary-vehicle starts and one/two-player arrivals;
- same/adjacent/cross-city and all three island regions;
- native stations and all three ferry routes both ways;
- repeated/rapid-confirmation/cancelled travel, F8, modal scanners, disguise wheel, focus loss,
  camera recovery, and Free Run timer regression.

Any unsafe placement, missing eligible destination, native train/ferry change,
or activity bypass reopens the owning task and blocks completion.

- [ ] **Step 6: Commit documentation and verified results**

```powershell
git add -- README.md docs/project-context.md docs/extended-fast-travel.md
git commit -m "Document extended fast travel"
```

- [ ] **Step 7: Final repository check**

```powershell
git status --short --branch
git log --oneline -10
```

Expected: only intentional commits are present; no game files, saves, local
configuration, generated binaries, or `Release/obj` analysis artifacts are
tracked. Do not push, tag, or publish a release without a separate user request.
