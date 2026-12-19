#include "ExtendedFastTravelHooks.h"

#include "FreeRunTimerHooks.h"

#include <Windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>

namespace lcu_fast_travel
{
	namespace
	{
		// All addresses and field offsets in this file target Steam executable
		// 1.0.0.15609011. docs/extended-fast-travel.md records the corresponding
		// disassembly and packed game-data evidence.
		constexpr std::uintptr_t UpdateMapInfoPanelRva = 0x25AAF0;
		constexpr std::uintptr_t HandleMapEventRva = 0x227F50;
		constexpr std::uintptr_t LookupPinPresentationRva = 0x2592B0;
		constexpr std::uintptr_t ShowFastTravelPresentationRva = 0x25B160;
		constexpr std::uintptr_t BeginFastTravelRva = 0x227AE0;
		constexpr std::uintptr_t DispatchFastTravelRva = 0x229900;
		constexpr std::uintptr_t JobSystemManagerLoadRva = 0x0DD950;
		constexpr std::uintptr_t UpdateWorldSystemsRva = 0x8E89E0;
		constexpr std::uintptr_t HandleStreamingAreaEventRva = 0x610D70;
		constexpr std::uintptr_t DestroyStreamingAreaManagerRva = 0x610870;
		constexpr std::uintptr_t AreStreamingAreasReadyRva = 0x6122C0;
		constexpr std::uintptr_t EnsureStreamingLevelRva = 0x803C60;
		constexpr std::uintptr_t LookupLevelDefinitionRva = 0x805A00;
		constexpr std::uintptr_t ResolveLoadableLeafRva = 0x60CDB0;
		constexpr std::uintptr_t GetStreamingManagerRva = 0x606BE0;
		constexpr std::uintptr_t SetWorldEnabledRva = 0x60E2E0;
		constexpr std::uintptr_t RequestStreamingWorldRva = 0x608080;
		constexpr std::uintptr_t GetActivePlayerRva = 0x67A530;
		constexpr std::uintptr_t SetCharacterPositionRva = 0x6709F0;
		constexpr std::uintptr_t SetCharacterDirectionRva = 0x66F720;
		constexpr std::uintptr_t SetCharacterOverrideRva = 0x66F6C0;
		constexpr std::uintptr_t ResetCharacterControllerRva = 0x585260;
		constexpr std::uintptr_t AcquireTravelLockRva = 0x227630;
		constexpr std::uintptr_t ReleaseTravelLockRva = 0x228680;
		constexpr std::uintptr_t SelectFadeStageRva = 0x605770;
		constexpr std::uintptr_t StartFadeRva = 0x605830;
		constexpr std::uintptr_t SetFadeAmountRva = 0x6057D0;
		constexpr std::uintptr_t GetFadeAmountRva = 0x6055A0;
		constexpr std::uintptr_t ResolveMapPinRva = 0x28BAF0;
		constexpr std::uintptr_t ResolveLocalizationKeyRva = 0x2E2A50;
		constexpr std::uintptr_t IsCheatActiveRva = 0x7EFB40;
		constexpr std::uintptr_t IsFastTravelLockedRva = 0x2294C0;
		constexpr std::uintptr_t UnwrapLocatorRootRva = 0x0008860;
		constexpr std::uintptr_t ResolveGizmoRva = 0x58A750;
		constexpr std::uintptr_t GetGizmoChildRva = 0x583920;
		constexpr std::uintptr_t SuperFastTravelDescriptorRva = 0x1177828;
		constexpr std::uintptr_t MapPinSelectionEventDescriptorRva = 0x183FA28;
		constexpr std::uintptr_t MapPinActivationEventDescriptorRva = 0x183FAC8;
		constexpr std::uintptr_t LevelDefinitionCountRva = 0x1C7EB6C;
		constexpr std::uintptr_t LevelDefinitionTableRva = 0x1C7EB80;
		constexpr std::uintptr_t FadeManagerRva = 0x1C7FD48;

		constexpr std::size_t PinDescriptionIdOffset = 0x28;
		constexpr std::size_t PinNodeDataOffset = 0x20;
		constexpr std::size_t PinReferenceStringOffset = 0x00;
		constexpr std::size_t PinNameStringOffset = 0x30;
		constexpr std::size_t PinLinkedTravelObjectOffset = 0x18;
		constexpr std::size_t NativeStringLengthOffset = 0x02;
		constexpr std::size_t NativeStringPointerOffset = 0x08;
		constexpr std::size_t SelectionPinNodeOffset = 0x10;
		constexpr std::size_t SelectionActionModeOffset = 0x18;
		constexpr std::size_t SelectionActionAvailableOffset = 0x1C;
		constexpr std::size_t SelectionFastTravelVisibleOffset = 0x1D;
		constexpr std::size_t SelectionFastTravelEnabledOffset = 0x1E;
		constexpr std::size_t ControllerSelectedNameLengthOffset = 0x2AA;
		constexpr std::size_t ControllerSelectedNamePointerOffset = 0x2B0;
		constexpr std::size_t ControllerInlineNameBufferSize = 0x40;
		constexpr std::size_t PresentationRegistryCountOffset = 0x08;
		constexpr std::size_t PresentationRegistryFirstRowOffset = 0x10;
		constexpr std::size_t PresentationRegistryRowSize = 0x78;
		constexpr std::size_t PresentationRegistryCategoryOffset = 0x70;
		constexpr std::size_t LevelDefinitionSize = 0x188;
		constexpr std::size_t LevelDefinitionNamePointerOffset = 0x70;
		constexpr std::size_t LevelDefinitionStreamingLevelOffset = 0xB0;
		constexpr std::size_t StreamingLevelLocatorRootOffset = 0x98;
		constexpr std::size_t StreamingLevelEnableCountOffset = 0xAA;
		constexpr std::size_t StreamingLevelFlagsOffset = 0x2C8;
		constexpr std::size_t StreamingAreaManagerFlagsOffset = 0x1E1;
		constexpr std::size_t CharacterVehicleOwnerOffset = 0x428;
		constexpr std::size_t CharacterVehicleControlOffset = 0x430;
		constexpr std::size_t CharacterControllerOffset = 0x78;
		constexpr std::size_t ControllerPlayerIndexOffset = 0x328;
		constexpr std::size_t LocatorPositionXOffset = 0x88;
		constexpr std::size_t LocatorPositionYOffset = 0x8C;
		constexpr std::size_t LocatorPositionZOffset = 0x90;
		constexpr std::size_t LocatorDirectionOffset = 0x94;
		constexpr std::size_t LocatorNamePointerOffset = 0x30;
		constexpr std::size_t GizmoChildCountOffset = 0x90;
		constexpr std::uintptr_t StreamingLevelVtableRva = 0xD0B050;
		constexpr std::uintptr_t StreamingAreaManagerVtableRva = 0xD0B678;
		constexpr std::uint32_t FastTravelTrainCategoryHash = 0xB2117D0B;
		constexpr std::uint32_t LoggedEligiblePrompt = 1 << 0;
		constexpr std::uint32_t LoggedSelectionEvent = 1 << 1;
		constexpr std::uint32_t LoggedSelectionPrimaryPhase = 1 << 2;
		constexpr std::uint32_t LoggedSelectionConfirmationPhase = 1 << 3;
		constexpr std::uint32_t LoggedPresentationPrimaryPhase = 1 << 4;
		constexpr std::uint32_t LoggedPresentationConfirmationPhase = 1 << 5;
		constexpr std::uint32_t LoggedTrainPresentationConfig = 1 << 6;
		constexpr std::uint32_t LoggedDispatch = 1 << 7;
		constexpr std::uint32_t LoggedActivationEvent = 1 << 8;
		constexpr std::uint32_t LoggedEligibleActivation = 1 << 9;
		constexpr std::uint32_t LoggedBeginTravel = 1 << 10;
		constexpr std::uint32_t LoggedActivationModeZero = 1 << 11;
		constexpr std::uint32_t LoggedActivationModeOne = 1 << 12;
		constexpr std::uint32_t LoggedActivationStoredName = 1 << 13;
		constexpr std::uint32_t LoggedActivationRejectedName = 1 << 14;
		constexpr std::uint32_t LoggedActivationPinName = 1 << 15;
		constexpr std::uint32_t LoggedActivationDescriptionMatch = 1 << 16;
		constexpr std::uint32_t LoggedActivationCatalogMatch = 1 << 17;
		constexpr std::uint32_t LoggedActivationSafetyMatch = 1 << 18;
		constexpr std::uint32_t LoggedLinkedInterfaceType = 1 << 19;
		constexpr std::uint32_t LoggedLocatorHierarchy = 1 << 20;
		constexpr std::uint32_t LoggedDowntownBoothLevelDefinition = 1 << 21;
		constexpr std::uint32_t LoggedDowntownBoothLocator = 1 << 22;
		constexpr std::uint32_t LoggedTransitionQueued = 1 << 23;
		constexpr std::uint32_t LoggedTransitionStarted = 1 << 24;
		constexpr std::uint32_t LoggedTransitionRejected = 1 << 25;
		constexpr std::uint32_t LoggedTransitionReady = 1 << 26;
		constexpr std::uint32_t LoggedTransitionFirstPlacement = 1 << 27;
		constexpr std::uint32_t LoggedTransitionSecondPlacement = 1 << 28;
		constexpr std::uint32_t LoggedTransitionCleanup = 1 << 29;
		constexpr std::uint32_t LoggedTransitionAcquireInputs = 1u << 30;
		constexpr std::uint32_t LoggedTransitionSpatialReady = 1u << 31;
		constexpr std::string_view DowntownBoothPinName =
			"DisguiseBooth_NY_DT_2025";
		constexpr char DowntownBoothWorldName[] = "NY_Downtown_2025";
		constexpr char DowntownBoothGizmoName[] = "iDisguiseBooth_CMPLX";
		constexpr char DowntownBoothLocatorName[] = "DisguiseBooth_out";

		using UpdateMapInfoPanel = void(__fastcall*)(void*, void*);
		using HandleMapEvent = void(__fastcall*)(void*, void*, void*);
		using LookupPinPresentation = void*(__fastcall*)(void*, void*);
		using ShowFastTravelPresentation = void(__fastcall*)(void*, void*, bool, bool);
		using BeginFastTravel = void(__fastcall*)(void*, void*);
		using DispatchFastTravel = void(__fastcall*)(void*);
		using JobSystemManagerLoad = void(__fastcall*)(void*, void*);
		using UpdateWorldSystems = void(__fastcall*)(void*, void*, int*);
		using HandleStreamingAreaEvent = void(__fastcall*)(void*, void*, void*);
		using DestroyStreamingAreaManager = void*(__fastcall*)(void*, std::uint32_t);
		using AreStreamingAreasReady = bool(__fastcall*)(void*);
		using EnsureStreamingLevel = void(__fastcall*)(void*, bool);
		using LookupLevelDefinition = std::int32_t(__fastcall*)(const char*, void*,
			std::int32_t);
		using ResolveLoadableLeaf = void*(__fastcall*)(void*);
		using GetStreamingManager = void*(__fastcall*)();
		using SetWorldEnabled = void(__fastcall*)(void*, bool);
		using RequestStreamingWorld = void*(__fastcall*)(void*, void*, bool, void*);
		using GetActivePlayer = void*(__fastcall*)(std::uint32_t);
		using SetCharacterPosition = void(__fastcall*)(void*, const float*);
		using SetCharacterDirection = void(__fastcall*)(void*, std::uint16_t, bool);
		using SetCharacterOverride = void(__fastcall*)(void*, std::uint32_t, bool,
			const int*);
		using ResetCharacterController = void(__fastcall*)(void*, int);
		using AcquireTravelLock = std::uint8_t*(__fastcall*)(std::uint8_t*, bool);
		using ReleaseTravelLock = void(__fastcall*)(std::uint8_t*);
		using SelectFadeStage = bool(__fastcall*)(void*, const int*, int);
		using StartFade = void(__fastcall*)(void*, const void*, std::uint8_t);
		using SetFadeAmount = void(__fastcall*)(void*, float);
		using GetFadeAmount = float(__fastcall*)(void*);
		using IsEventType = bool(__fastcall*)(void*, const void*);
		using ResolveMapPin = void*(__fastcall*)(void*);
		using ResolveLocalizationKey = std::uint32_t(__fastcall*)(const char*);
		using IsCheatActive = int(__fastcall*)(const void*);
		using IsFastTravelLocked = bool(__fastcall*)();
		using UnwrapLocatorRoot = void*(__fastcall*)(void*);
		using ResolveGizmo = void*(__fastcall*)(void*, const char*, bool);
		using GetGizmoChild = void*(__fastcall*)(void*, std::int32_t);

		UpdateMapInfoPanel originalUpdateMapInfoPanel = nullptr;
		HandleMapEvent originalHandleMapEvent = nullptr;
		LookupPinPresentation originalLookupPinPresentation = nullptr;
		ShowFastTravelPresentation originalShowFastTravelPresentation = nullptr;
		BeginFastTravel originalBeginFastTravel = nullptr;
		DispatchFastTravel originalDispatchFastTravel = nullptr;
		JobSystemManagerLoad originalJobSystemManagerLoad = nullptr;
		UpdateWorldSystems originalUpdateWorldSystems = nullptr;
		HandleStreamingAreaEvent originalHandleStreamingAreaEvent = nullptr;
		DestroyStreamingAreaManager originalDestroyStreamingAreaManager = nullptr;
		AreStreamingAreasReady areStreamingAreasReady = nullptr;
		EnsureStreamingLevel ensureStreamingLevel = nullptr;
		LookupLevelDefinition lookupLevelDefinition = nullptr;
		ResolveLoadableLeaf resolveLoadableLeaf = nullptr;
		GetStreamingManager getStreamingManager = nullptr;
		SetWorldEnabled setWorldEnabled = nullptr;
		RequestStreamingWorld requestStreamingWorld = nullptr;
		GetActivePlayer getActivePlayer = nullptr;
		SetCharacterPosition setCharacterPosition = nullptr;
		SetCharacterDirection setCharacterDirection = nullptr;
		SetCharacterOverride setCharacterOverride = nullptr;
		ResetCharacterController resetCharacterController = nullptr;
		AcquireTravelLock acquireTravelLock = nullptr;
		ReleaseTravelLock releaseTravelLock = nullptr;
		SelectFadeStage selectFadeStage = nullptr;
		StartFade startFade = nullptr;
		SetFadeAmount setFadeAmount = nullptr;
		GetFadeAmount getFadeAmount = nullptr;
		ResolveMapPin resolveMapPin = nullptr;
		ResolveLocalizationKey resolveLocalizationKey = nullptr;
		IsCheatActive isCheatActive = nullptr;
		IsFastTravelLocked isFastTravelLocked = nullptr;
		UnwrapLocatorRoot unwrapLocatorRoot = nullptr;
		ResolveGizmo resolveGizmo = nullptr;
		GetGizmoChild getGizmoChild = nullptr;
		const void* superFastTravelDescriptor = nullptr;
		const void* mapPinSelectionEventDescriptor = nullptr;
		const void* mapPinActivationEventDescriptor = nullptr;
		Options configuredOptions;
		std::uint32_t nativeTrainDescriptionId = 0;
		std::uint32_t vehicleCallInDescriptionId = 0;
		std::uint32_t helipadDescriptionId = 0;
		std::uint32_t disguiseBoothDescriptionId = 0;
		bool descriptionIdsResolved = false;
		volatile LONG diagnosticLogMask = 0;
		volatile LONG transitionSpatialReadinessArmed = 0;
		volatile LONG transitionSpatialReady = 0;
		void* volatile cachedStreamingAreaManager = nullptr;
		std::uintptr_t gameModuleBase = 0;
		std::array<void*, 10> hookTargets{};
		std::size_t hookCount = 0;
		TransitionState transitionState;
		const Destination* transitionDestination = nullptr;
		std::uint32_t transitionPlayerIndex = 0;
		std::uint8_t transitionLockOwner = 0;
		bool transitionForceBitOwned = false;
		bool transitionEnableOwned = false;
		bool transitionFadeOwned = false;
		bool transitionAiOverrideOwned = false;
		bool transitionPlacementCommitted = false;
		void* transitionWorldIdentity = nullptr;
		void* retainedDowntownWorldIdentity = nullptr;
		bool retainedDowntownEnableOwned = false;
		bool retainedDowntownForceBitOwned = false;
		std::uint8_t fadeOwnerToken = 0;

		template<typename T>
		T ReadUnaligned(const void* object, std::size_t offset) noexcept
		{
			T value{};
			std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
			return value;
		}

		void LogDiagnosticOnce(std::uint32_t stage, const char* message) noexcept
		{
			// World-level construction may run on a streaming/script worker while the
			// map hooks run on the main thread. Atomically claim each log milestone so
			// diagnostic I/O cannot introduce a C++ data race into the code under test.
			const LONG previous = InterlockedOr(&diagnosticLogMask,
				static_cast<LONG>(stage));
			if ((previous & static_cast<LONG>(stage)) != 0)
			{
				return;
			}

			// This temporary diagnostic records each milestone only once per process,
			// keeping synchronous UI-hook I/O bounded while still distinguishing which
			// native boundary rejected a custom pin during an in-game test.
			const HANDLE file = CreateFileW(L"lcu-extended-fast-travel.log",
				FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
				FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file == INVALID_HANDLE_VALUE)
			{
				return;
			}

			SYSTEMTIME time{};
			GetLocalTime(&time);
			char line[256] = {};
			const int length = std::snprintf(line, sizeof(line),
				"%04u-%02u-%02u %02u:%02u:%02u.%03u %s\r\n",
				static_cast<unsigned int>(time.wYear),
				static_cast<unsigned int>(time.wMonth),
				static_cast<unsigned int>(time.wDay),
				static_cast<unsigned int>(time.wHour),
				static_cast<unsigned int>(time.wMinute),
				static_cast<unsigned int>(time.wSecond),
				static_cast<unsigned int>(time.wMilliseconds), message);
			if (length > 0)
			{
				DWORD written = 0;
				const std::size_t available = sizeof(line) - 1;
				const DWORD bytes = static_cast<DWORD>(
					static_cast<std::size_t>(length) < available ? length : available);
				WriteFile(file, line, bytes, &written, nullptr);
			}
			CloseHandle(file);
		}

		void* FindDowntownBoothDefinition() noexcept
		{
			const std::byte* table = ReadUnaligned<const std::byte*>(
				reinterpret_cast<const void*>(gameModuleBase + LevelDefinitionTableRva), 0);
			const std::int32_t count = ReadUnaligned<std::int32_t>(
				reinterpret_cast<const void*>(gameModuleBase + LevelDefinitionCountRva), 0);
			if (!table || count <= 0 || !lookupLevelDefinition)
			{
				return nullptr;
			}

			// Use the game's own exact-name lookup rather than imposing a proxy-side
			// table bound. Live evidence proved the parser's 0x4B0 argument is not a
			// hard record capacity: this supported build owns 1,490 definitions.
			const std::int32_t index = lookupLevelDefinition(DowntownBoothWorldName,
				const_cast<std::byte*>(table), count);
			if (index < 0 || index >= count)
			{
				return nullptr;
			}
			return const_cast<std::byte*>(table) +
				static_cast<std::size_t>(index) * LevelDefinitionSize;
		}

		void* ReadValidatedDowntownWorld(void** definitionOut = nullptr) noexcept
		{
			void* definition = FindDowntownBoothDefinition();
			if (definitionOut)
			{
				*definitionOut = definition;
			}
			void* world = definition ? ReadUnaligned<void*>(definition,
				LevelDefinitionStreamingLevelOffset) : nullptr;
			void* vtable = world ? ReadUnaligned<void*>(world, 0) : nullptr;
			if (!vtable || reinterpret_cast<std::uintptr_t>(vtable) - gameModuleBase !=
				StreamingLevelVtableRva)
			{
				return nullptr;
			}
			return world;
		}

		void* ResolveDowntownLocator(void* world) noexcept
		{
			if (!world || !unwrapLocatorRoot || !resolveGizmo || !getGizmoChild)
			{
				return nullptr;
			}
			void* owner = ReadUnaligned<void*>(world, StreamingLevelLocatorRootOffset);
			void* root = owner ? unwrapLocatorRoot(owner) : nullptr;
			if (!root)
			{
				return nullptr;
			}

			// The Downtown level does not flatten builder locators into its top-level
			// locator list. RVA 0x58A750 searches the root's gizmo list at +0x128 and
			// returns the placed iDisguiseBooth_CMPLX instance. Native callers then read
			// that object's child count at +0x90 and use RVA 0x583920 to retrieve each
			// child. This two-stage lookup mirrors that ownership hierarchy; passing a
			// dotted compound name to top-level locator resolver 0x58A6F0 can never find
			// DisguiseBooth_out because that resolver performs one exact string compare.
			void* booth = resolveGizmo(root, DowntownBoothGizmoName, false);
			if (!booth)
			{
				return nullptr;
			}

			const std::int32_t childCount = ReadUnaligned<std::int32_t>(booth,
				GizmoChildCountOffset);
			if (childCount <= 0 || childCount > 4096)
			{
				// Shipped native loops trust this count. The extra upper bound prevents a
				// corrupt or ABI-incompatible object from turning a failed lookup into a
				// long update-thread walk.
				return nullptr;
			}

			for (std::int32_t index = 0; index < childCount; ++index)
			{
				void* child = getGizmoChild(booth, index);
				const char* name = child ? ReadUnaligned<const char*>(child,
					LocatorNamePointerOffset) : nullptr;
				if (name && std::strcmp(name, DowntownBoothLocatorName) == 0)
				{
					return child;
				}
			}
			return nullptr;
		}

		void LogDowntownLocatorHierarchy(void* world) noexcept
		{
			// A timeout snapshot is more useful than per-frame tracing here. Capture the
			// exact native hierarchy once, while the transition still owns the streaming
			// request, so cleanup cannot erase the evidence we need to distinguish a
			// missing placed gizmo from an unexpected builder-child name.
			void* owner = world ? ReadUnaligned<void*>(world,
				StreamingLevelLocatorRootOffset) : nullptr;
			void* root = owner && unwrapLocatorRoot ? unwrapLocatorRoot(owner) : nullptr;
			void* booth = root && resolveGizmo ?
				resolveGizmo(root, DowntownBoothGizmoName, false) : nullptr;
			const std::int32_t childCount = booth ?
				ReadUnaligned<std::int32_t>(booth, GizmoChildCountOffset) : 0;

			const char* names[4] = { "-", "-", "-", "-" };
			if (booth && getGizmoChild && childCount > 0 && childCount <= 4096)
			{
				const std::int32_t inspectedCount = childCount < 4 ? childCount : 4;
				for (std::int32_t index = 0; index < inspectedCount; ++index)
				{
					void* child = getGizmoChild(booth, index);
					const char* name = child ? ReadUnaligned<const char*>(child,
						LocatorNamePointerOffset) : nullptr;
					names[index] = name ? name : "<null>";
				}
			}

			char message[256] = {};
			std::snprintf(message, sizeof(message),
				"Downtown locator hierarchy: root=%p booth=%p children=%d "
				"names=[%.28s|%.28s|%.28s|%.28s]",
				root, booth, childCount, names[0], names[1], names[2], names[3]);
			LogDiagnosticOnce(LoggedLocatorHierarchy, message);
		}

		bool ReadTransitionArrivalTransform(float (&position)[4],
			std::uint16_t& direction) noexcept
		{
			if (!transitionDestination)
			{
				return false;
			}

			// The selected Destination is a pointer into the process-lifetime constexpr
			// catalog, not into map or streaming memory. This is why it is safe to retain
			// across the asynchronous fade. Every catalog transform was composed offline
			// from shipped .giz placement data and an authored builder-local walking point;
			// no screen-space map coordinate or borrowed native locator survives here.
			position[0] = transitionDestination->arrivalX;
			position[1] = transitionDestination->arrivalY;
			position[2] = transitionDestination->arrivalZ;
			position[3] = 1.0f;
			direction = transitionDestination->arrivalDirection;
			return true;
		}

		bool CharacterHasVehicle(void* character) noexcept
		{
			void* wrapper = ReadUnaligned<void*>(character, CharacterVehicleOwnerOffset);
			void* control = ReadUnaligned<void*>(character, CharacterVehicleControlOffset);
			if (!wrapper && !control)
			{
				return false;
			}
			// Character_GetVehicle at RVA 0x112C80 passes this exact character base to
			// accessor RVA 0x0006D00, which copies the two fields and increments the
			// control block. We inspect the same reference without retaining it because
			// this code already runs on the game's update thread and uses the result only
			// for the current transition step. A partial reference is treated as unsafe.
			if (!wrapper || !control)
			{
				return true;
			}
			if (ReadUnaligned<std::int32_t>(control, 4) == 0)
			{
				return false;
			}
			return ReadUnaligned<void*>(wrapper, 0) != nullptr;
		}

		void* AcquireSingleOnFootCharacter() noexcept
		{
			if (!getActivePlayer || transitionPlayerIndex > 1)
			{
				return nullptr;
			}
			void* character = getActivePlayer(transitionPlayerIndex);
			if (!character || CharacterHasVehicle(character))
			{
				return nullptr;
			}
			// GetActivePlayer returns the native character base used directly by shipped
			// callers of position RVA 0x6709F0, direction RVA 0x66F720, AI override RVA
			// 0x66F6C0, and Character_GetVehicle. RVA 0x7EF080 must not be used here: it
			// returns a separately allocated 0x1F8-byte active-state object, so treating
			// that result as a character makes offsets such as +0x428 out of bounds.
			// This first live prototype moves only the initiating player. Slot 1 can be
			// non-null in a normal one-player session, so it is not a reliable co-op gate.
			return character;
		}

		void ApplyAiOverride(void* character, bool enabled) noexcept
		{
			const int one = 1;
			setCharacterOverride(character, 0x5C, enabled, &one);
			void* controller = ReadUnaligned<void*>(character, CharacterControllerOffset);
			if (controller)
			{
				resetCharacterController(controller, 0);
			}
		}

		void* ReadFadeManager() noexcept
		{
			return gameModuleBase ? ReadUnaligned<void*>(
				reinterpret_cast<const void*>(gameModuleBase + FadeManagerRva), 0) : nullptr;
		}

		bool BeginFade(std::uint8_t mode, float startingAmount) noexcept
		{
			void* manager = ReadFadeManager();
			if (!manager || !selectFadeStage || !startFade || !setFadeAmount)
			{
				return false;
			}
			const int stage = 6;
			selectFadeStage(manager, &stage, 0);
			startFade(manager, &fadeOwnerToken, mode);
			setFadeAmount(manager, startingAmount);
			return true;
		}

		bool StartOwnedTransition() noexcept
		{
			transitionPlacementCommitted = false;
			InterlockedExchange(&transitionSpatialReadinessArmed, 0);
			InterlockedExchange(&transitionSpatialReady, 0);
			void* selectedPlayer = getActivePlayer && transitionPlayerIndex <= 1 ?
				getActivePlayer(transitionPlayerIndex) : nullptr;
			void* otherPlayer = getActivePlayer && transitionPlayerIndex <= 1 ?
				getActivePlayer(transitionPlayerIndex == 0 ? 1 : 0) : nullptr;
			const bool vehicleReference = selectedPlayer ?
				CharacterHasVehicle(selectedPlayer) : false;
			void* character = selectedPlayer && !vehicleReference ?
				selectedPlayer : nullptr;
			char acquisitionMessage[256] = {};
			std::snprintf(acquisitionMessage, sizeof(acquisitionMessage),
				"Extended travel acquire inputs: index=%u destination=%.*s player=%p "
				"other=%p character=%p vehicleRef=%u fadeManager=%p",
				transitionPlayerIndex,
				static_cast<int>(transitionDestination ?
					transitionDestination->pinName.size() : 0),
				transitionDestination ? transitionDestination->pinName.data() : "",
				selectedPlayer, otherPlayer,
				character, vehicleReference ? 1u : 0u, ReadFadeManager());
			LogDiagnosticOnce(LoggedTransitionAcquireInputs, acquisitionMessage);
			if (!transitionDestination || !character || !acquireTravelLock ||
				!releaseTravelLock || !setCharacterOverride ||
				!resetCharacterController || !ReadFadeManager())
			{
				return false;
			}

			// Every extended destination is a spatial place inside the already-running
			// Lego_City gameplay context, not a standalone level destination. Preserve
			// that context and let its position-driven streamer discover the destination
			// after the first authored coordinate write. Replacing Lego_City with a tile
			// is what caused the earlier black sky, fixed camera, and unusable map.
			acquireTravelLock(&transitionLockOwner, true);
			ApplyAiOverride(character, true);
			transitionAiOverrideOwned = true;
			if (!BeginFade(2, 0.0f))
			{
				return false;
			}
			transitionFadeOwned = true;
			LogDiagnosticOnce(LoggedTransitionStarted,
				"extended travel preserved Lego_City and acquired control, lock, and fade");
			return true;
		}

		bool ObserveCityStreamingReadiness() noexcept
		{
			if (!areStreamingAreasReady ||
				InterlockedCompareExchange(&transitionSpatialReadinessArmed, 0, 0) == 0)
			{
				return false;
			}

			void* manager = InterlockedCompareExchangePointer(
				reinterpret_cast<PVOID volatile*>(&cachedStreamingAreaManager),
				nullptr, nullptr);
			if (!manager)
			{
				return false;
			}

			// The event hook captures this process-lifetime city manager, while the
			// deleting-destructor hook clears it before native destruction begins. Check
			// the exact RTTI-backed vtable as an additional ABI guard before reading its
			// flags or calling the native predicate from the main update thread.
			void* vtable = ReadUnaligned<void*>(manager, 0);
			if (reinterpret_cast<std::uintptr_t>(vtable) - gameModuleBase !=
				StreamingAreaManagerVtableRva)
			{
				return false;
			}

			const std::uint8_t flags = ReadUnaligned<std::uint8_t>(manager,
				StreamingAreaManagerFlagsOffset);
			if ((flags & 0x01) == 0 || !areStreamingAreasReady(manager))
			{
				return false;
			}

			if (InterlockedCompareExchange(&transitionSpatialReady, 1, 0) == 0)
			{
				LogDiagnosticOnce(LoggedTransitionSpatialReady,
					"city streaming areas reported extended destination readiness");
			}
			return true;
		}

		TransitionObservation ObserveTransition() noexcept
		{
			TransitionObservation observation;
			observation.nowMilliseconds = GetTickCount64();
			void* manager = ReadFadeManager();
			const float fade = manager && getFadeAmount ? getFadeAmount(manager) : 0.0f;
			observation.screenBlack = fade >= 0.999f;
			observation.screenClear = fade <= 0.001f;

			const bool firstPlacementPending = transitionState.Phase() ==
				TransitionPhase::WaitingForArrival;
			// The first placement is intentionally allowed before the destination tile
			// exists. Moving Chase while Lego_City remains current is the stimulus used
			// by ordinary traversal to load the new spatial neighborhood. Definition
			// +0xB0 remained null during the successful hand test, so the second phase
			// now consumes the city area manager's own post-enumeration readiness result
			// instead of waiting for an unrelated loader-owned cache.
			observation.destinationFullyLoaded = firstPlacementPending ||
				ObserveCityStreamingReadiness();

			if (observation.destinationFullyLoaded)
			{
				float position[4] = {};
				std::uint16_t direction = 0;
				observation.arrivalResolved = ReadTransitionArrivalTransform(position,
					direction);
			}
			observation.playersReady = AcquireSingleOnFootCharacter() != nullptr;
			return observation;
		}

		bool PlacePlayerAtDestination() noexcept
		{
			void* character = AcquireSingleOnFootCharacter();
			float position[4] = {};
			std::uint16_t direction = 0;
			if (!character || !setCharacterPosition ||
				!setCharacterDirection ||
				!ReadTransitionArrivalTransform(position, direction))
			{
				return false;
			}

			setCharacterPosition(character, position);
			setCharacterDirection(character, direction, true);
			return true;
		}

		void CleanupOwnedTransition() noexcept
		{
			const bool downtownDiagnostic = transitionDestination &&
				transitionDestination->pinName == DowntownBoothPinName;
			void* snapshotAreaManager = InterlockedCompareExchangePointer(
				reinterpret_cast<PVOID volatile*>(&cachedStreamingAreaManager),
				nullptr, nullptr);
			void* snapshotAreaVtable = snapshotAreaManager ?
				ReadUnaligned<void*>(snapshotAreaManager, 0) : nullptr;
			const bool snapshotAreaValid = snapshotAreaVtable &&
				reinterpret_cast<std::uintptr_t>(snapshotAreaVtable) - gameModuleBase ==
				StreamingAreaManagerVtableRva;
			const std::uint8_t snapshotAreaFlags = snapshotAreaValid ?
				ReadUnaligned<std::uint8_t>(snapshotAreaManager,
					StreamingAreaManagerFlagsOffset) : 0;
			// Disarm before releasing any native ownership so a late streaming event
			// cannot publish readiness into the next single-flight request.
			InterlockedExchange(&transitionSpatialReadinessArmed, 0);
			InterlockedExchange(&transitionSpatialReady, 0);
			// Capture the final readiness state before releasing ownership. On timeout,
			// this distinguishes an unsubmitted world, incomplete load, missing locator
			// root, and lost player without adding per-frame log I/O to the update hook.
			// The old loader-world diagnostic is meaningful only for the Downtown booth;
			// the generalized transport deliberately does not instantiate or retain any
			// destination tile as a standalone world. Other destinations therefore skip
			// this borrowed-cache inspection instead of logging Downtown state for them.
			void* snapshotWorld = downtownDiagnostic ? ReadValidatedDowntownWorld() : nullptr;
			void* snapshotLeaf = snapshotWorld && resolveLoadableLeaf ?
				resolveLoadableLeaf(snapshotWorld) : nullptr;
			char cleanupMessage[384] = {};
			std::snprintf(cleanupMessage, sizeof(cleanupMessage),
				"Extended cleanup snapshot: world=%p flags=0x%02X enables=%u root=%p "
				"leaf=%p leafFlags=0x%02X area=%p areaFlags=0x%02X "
				"playerReady=%u committed=%u",
				snapshotWorld,
				static_cast<unsigned int>(snapshotWorld ?
					ReadUnaligned<std::uint8_t>(snapshotWorld,
						StreamingLevelFlagsOffset) : 0),
				static_cast<unsigned int>(snapshotWorld ?
					ReadUnaligned<std::uint16_t>(snapshotWorld,
						StreamingLevelEnableCountOffset) : 0),
				snapshotWorld ? ReadUnaligned<void*>(snapshotWorld,
					StreamingLevelLocatorRootOffset) : nullptr,
				snapshotLeaf,
				static_cast<unsigned int>(snapshotLeaf ?
					ReadUnaligned<std::uint8_t>(snapshotLeaf,
						StreamingLevelFlagsOffset) : 0),
				snapshotAreaValid ? snapshotAreaManager : nullptr,
				static_cast<unsigned int>(snapshotAreaFlags),
				AcquireSingleOnFootCharacter() ? 1u : 0u,
				transitionPlacementCommitted ? 1u : 0u);
			LogDiagnosticOnce(LoggedTransitionCleanup, cleanupMessage);
			if (downtownDiagnostic)
			{
				LogDowntownLocatorHierarchy(snapshotWorld);
			}

			if (transitionFadeOwned)
			{
				// A timeout can bypass the normal StartFadeIn command. Always request a
				// clear screen before dropping our fade ownership. Normal completion has
				// already reached zero opacity, so restarting from 1.0 here would produce
				// a one-frame black flash and is deliberately avoided.
				void* manager = ReadFadeManager();
				if (!manager || !getFadeAmount || getFadeAmount(manager) > 0.001f)
				{
					BeginFade(1, 1.0f);
				}
				transitionFadeOwned = false;
			}
			if (transitionAiOverrideOwned)
			{
				void* character = AcquireSingleOnFootCharacter();
				if (character)
				{
					ApplyAiOverride(character, false);
				}
				transitionAiOverrideOwned = false;
			}
			if (transitionEnableOwned)
			{
				void* currentWorld = ReadValidatedDowntownWorld();
				if (currentWorld == transitionWorldIdentity && setWorldEnabled)
				{
					if (transitionPlacementCommitted)
					{
						// Live inspection after the previous prototype showed that our count of
						// one became zero at cleanup and no spatial/native owner replaced it.
						// That disabled the sky, camera, and map while Chase remained at the
						// destination. Preserve the sole reference after committed movement;
						// a later prototype can narrow its release point once native handoff is
						// identified without reintroducing the destructive zero-count window.
						retainedDowntownWorldIdentity = currentWorld;
						retainedDowntownEnableOwned = true;
					}
					else
					{
						// Before movement, balancing the saturating +0xAA increment is safe and
						// prevents a failed attempt from pinning an unused tile in memory.
						setWorldEnabled(currentWorld, false);
					}
				}
				transitionEnableOwned = false;
			}
			if (transitionForceBitOwned)
			{
				void* currentWorld = ReadValidatedDowntownWorld();
				if (currentWorld == transitionWorldIdentity)
				{
					if (transitionPlacementCommitted)
					{
						// The force bit is retained under the same post-placement rule as the
						// enable count. This branch matters only when the bit was initially clear;
						// the observed Downtown object already had a native force owner.
						retainedDowntownWorldIdentity = currentWorld;
						retainedDowntownForceBitOwned = true;
					}
					else
					{
						std::uint8_t flags = ReadUnaligned<std::uint8_t>(currentWorld,
							StreamingLevelFlagsOffset);
						flags = static_cast<std::uint8_t>(flags & ~0x02);
						std::memcpy(static_cast<std::byte*>(currentWorld) +
							StreamingLevelFlagsOffset, &flags, sizeof(flags));
					}
				}
				transitionForceBitOwned = false;
			}
			transitionWorldIdentity = nullptr;
			transitionPlacementCommitted = false;
			if (transitionLockOwner && releaseTravelLock)
			{
				releaseTravelLock(&transitionLockOwner);
			}
			// Clear the immutable catalog pointer only after the final native operation.
			// A cancelled or timed-out transition follows this same cleanup path, so the
			// next request can never inherit the previous destination's coordinates.
			transitionDestination = nullptr;
		}

		void ExecuteTransitionCommand(TransitionCommand command) noexcept
		{
			switch (command)
			{
			case TransitionCommand::StartOwnedTransition:
				if (!StartOwnedTransition())
				{
					LogDiagnosticOnce(LoggedTransitionRejected,
						"extended travel rejected unavailable, co-op, or non-on-foot state");
					transitionState.Cancel();
				}
				break;
			case TransitionCommand::PlacePlayersFirstPass:
				LogDiagnosticOnce(LoggedTransitionReady,
					"extended travel reached black, resolved, ready state");
				if (PlacePlayerAtDestination())
				{
					// From this instruction onward failure cleanup must preserve destination
					// streaming: Chase has crossed the point where returning to origin is safe.
					transitionPlacementCommitted = true;
					// Arm only after the position write succeeds. This prevents an area event
					// triggered synchronously by the write from mistaking the origin's already-
					// stable area graph for destination readiness.
					InterlockedExchange(&transitionSpatialReady, 0);
					InterlockedExchange(&transitionSpatialReadinessArmed, 1);
					LogDiagnosticOnce(LoggedTransitionFirstPlacement,
						"extended travel completed first placement");
				}
				else
				{
					transitionState.Cancel();
				}
				break;
			case TransitionCommand::PlacePlayersSecondPass:
				if (PlacePlayerAtDestination())
				{
					LogDiagnosticOnce(LoggedTransitionSecondPlacement,
						"extended travel completed second placement");
				}
				else
				{
					transitionState.Cancel();
				}
				break;
			case TransitionCommand::StartFadeIn:
				if (!transitionFadeOwned || !BeginFade(1, 1.0f))
				{
					transitionState.Cancel();
				}
				break;
			case TransitionCommand::CleanupOwnedTransition:
				CleanupOwnedTransition();
				break;
			default:
				break;
			}
		}

		void LogDowntownBoothLevelDefinitionDiagnostic(
			std::string_view selectedPinName) noexcept
		{
			if (selectedPinName != DowntownBoothPinName || gameModuleBase == 0)
			{
				return;
			}

			// RVA 0x805A00 performs the game's own lookup by walking this loader-owned
			// table with a 0x188-byte stride and comparing the pointer at record +0x70.
			// Repeating that read-only walk here proves the authored world definition is
			// available at the already-stable final-dispatch boundary. Deliberately do
			// not call ensure routine 0x803C60: it can allocate and register a
			// StreamingLevel, which remains outside this diagnostic's mutation budget.
			const auto* tableSlot = reinterpret_cast<const void*>(
				gameModuleBase + LevelDefinitionTableRva);
			const auto* countSlot = reinterpret_cast<const void*>(
				gameModuleBase + LevelDefinitionCountRva);
			const std::byte* table = ReadUnaligned<const std::byte*>(tableSlot, 0);
			const std::int32_t count = ReadUnaligned<std::int32_t>(countSlot, 0);
			if (!table || count <= 0)
			{
				// The native count is the authoritative iteration bound. A previous
				// prototype incorrectly treated parser argument 0x4B0 as a record cap,
				// while runtime inspection proved this build owns 1,490 definitions.
				char message[192] = {};
				std::snprintf(message, sizeof(message),
					"Downtown booth level-definition table invalid: table=%p count=%d",
					table, count);
				LogDiagnosticOnce(LoggedDowntownBoothLevelDefinition, message);
				return;
			}

			for (std::int32_t index = 0; index < count; ++index)
			{
				const std::byte* definition = table +
					static_cast<std::size_t>(index) * LevelDefinitionSize;
				const char* worldName = ReadUnaligned<const char*>(definition,
					LevelDefinitionNamePointerOffset);
				if (!worldName || std::strncmp(worldName, DowntownBoothWorldName,
					sizeof(DowntownBoothWorldName)) != 0)
				{
					continue;
				}

				// Definition +0xB0 is a manager-owned cache, not an owning reference held
				// by this proxy. Reading it synchronously is safe for this diagnostic; it
				// must never be retained across frames without first proving the world
				// manager's reload and shutdown lifecycle.
				void* streamingLevel = ReadUnaligned<void*>(definition,
					LevelDefinitionStreamingLevelOffset);
				void* vtable = streamingLevel ?
					ReadUnaligned<void*>(streamingLevel, 0) : nullptr;
				char message[256] = {};
				std::snprintf(message, sizeof(message),
					"Downtown booth level definition: index=%d definition=%p "
					"streamingLevel=%p vtable=0x%llX",
					index, definition, streamingLevel,
					static_cast<unsigned long long>(
						vtable ? reinterpret_cast<std::uintptr_t>(vtable) - gameModuleBase : 0));
				LogDiagnosticOnce(LoggedDowntownBoothLevelDefinition, message);

				if (!streamingLevel || !vtable ||
					reinterpret_cast<std::uintptr_t>(vtable) - gameModuleBase !=
						StreamingLevelVtableRva ||
					!unwrapLocatorRoot || !resolveGizmo || !getGizmoChild)
				{
					// A null cache is expected for lazy definitions. A mismatched vtable is
					// treated as a hard ABI failure: never call locator methods on an object
					// whose concrete native type has not been proven.
					LogDiagnosticOnce(LoggedDowntownBoothLocator,
						"Downtown booth locator was not inspected because its world was unavailable");
					return;
				}

				void* locator = ResolveDowntownLocator(streamingLevel);
				if (!locator)
				{
					LogDiagnosticOnce(LoggedDowntownBoothLocator,
						"Downtown booth world existed but its authored exit locator did not resolve");
					return;
				}

				// Native consumers of 0x583920 read these exact transform fields from a
				// complex gizmo child. Copy them into the log immediately; the result is
				// manager-owned and must not escape this callback or survive a streaming
				// reset.
				const float x = ReadUnaligned<float>(locator, LocatorPositionXOffset);
				const float y = ReadUnaligned<float>(locator, LocatorPositionYOffset);
				const float z = ReadUnaligned<float>(locator, LocatorPositionZOffset);
				const std::int32_t direction = ReadUnaligned<std::int32_t>(locator,
					LocatorDirectionOffset);
				std::snprintf(message, sizeof(message),
					"Downtown booth exit locator: locator=%p position=(%.3f, %.3f, %.3f) "
					"direction=%d",
					locator, static_cast<double>(x), static_cast<double>(y),
					static_cast<double>(z), direction);
				LogDiagnosticOnce(LoggedDowntownBoothLocator, message);
				return;
			}

			LogDiagnosticOnce(LoggedDowntownBoothLevelDefinition,
				"Downtown booth world was absent from the loader-owned definition table");
		}

		class ScopedDescriptionId
		{
		public:
			ScopedDescriptionId(void* selectedPin, std::uint32_t replacement) noexcept :
				field(static_cast<std::byte*>(selectedPin) + PinDescriptionIdOffset),
				original(ReadUnaligned<std::uint32_t>(selectedPin, PinDescriptionIdOffset))
			{
				// RVA 0x25AAF0 compares this field with the train-description identifier
				// solely to choose the action label. The original value is restored before
				// returning, so pin identity and the eventual selected name remain native.
				std::memcpy(field, &replacement, sizeof(replacement));
			}

			~ScopedDescriptionId()
			{
				std::memcpy(field, &original, sizeof(original));
			}

			ScopedDescriptionId(const ScopedDescriptionId&) = delete;
			ScopedDescriptionId& operator=(const ScopedDescriptionId&) = delete;

		private:
			std::byte* field;
			std::uint32_t original;
		};

		class ScopedPinReference
		{
		public:
			ScopedPinReference(void* pinData, std::uint16_t replacementLength,
				const char* replacementPointer) noexcept :
				lengthField(static_cast<std::byte*>(pinData) + PinReferenceStringOffset +
					NativeStringLengthOffset),
				pointerField(static_cast<std::byte*>(pinData) + PinReferenceStringOffset +
					NativeStringPointerOffset),
				originalLength(ReadUnaligned<std::uint16_t>(pinData,
					PinReferenceStringOffset + NativeStringLengthOffset)),
				originalPointer(ReadUnaligned<const char*>(pinData,
					PinReferenceStringOffset + NativeStringPointerOffset))
			{
				// MapPins.txt parser callback RVA 0x234840 stores pinName in the
				// record's native string at +0x30, while RVA 0x234940 stores the
				// optional fast-travel reference at +0x00. Activation RVA 0x228152
				// reads only the reference's 16-bit length and data pointer before
				// copying it into the controller. Borrow those two immutable pinName
				// fields for this synchronous call instead of mutating string ownership,
				// capacity, the pin category, or the persistent map record.
				std::memcpy(lengthField, &replacementLength, sizeof(replacementLength));
				std::memcpy(pointerField, &replacementPointer, sizeof(replacementPointer));
			}

			~ScopedPinReference()
			{
				std::memcpy(lengthField, &originalLength, sizeof(originalLength));
				std::memcpy(pointerField, &originalPointer, sizeof(originalPointer));
			}

			ScopedPinReference(const ScopedPinReference&) = delete;
			ScopedPinReference& operator=(const ScopedPinReference&) = delete;

		private:
			std::byte* lengthField;
			std::byte* pointerField;
			std::uint16_t originalLength;
			const char* originalPointer;
		};

		bool EnsureDescriptionIds() noexcept
		{
			if (descriptionIdsResolved)
			{
				return true;
			}
			if (!resolveLocalizationKey)
			{
				return false;
			}

			// The executable's localization registry is populated after DLL attach.
			// Resolve on the first live map callback rather than under the loader lock;
			// a not-yet-ready registry simply leaves this frame on the native path and
			// can be retried on the next information-panel update.
			const std::uint32_t trainId = resolveLocalizationKey("MAP_ICON_FT_TRAIN_DESC");
			const std::uint32_t vehicleId = resolveLocalizationKey("MAP_ICON_VEHDROP_DESC");
			const std::uint32_t helipadId = resolveLocalizationKey("MAP_ICON_HELIPAD_DESC");
			const std::uint32_t boothId = resolveLocalizationKey("UI_DISBOOTH_HINT");
			if (trainId == UINT32_MAX || vehicleId == UINT32_MAX ||
				helipadId == UINT32_MAX || boothId == UINT32_MAX ||
				vehicleId == helipadId || vehicleId == boothId || helipadId == boothId)
			{
				return false;
			}

			nativeTrainDescriptionId = trainId;
			vehicleCallInDescriptionId = vehicleId;
			helipadDescriptionId = helipadId;
			disguiseBoothDescriptionId = boothId;
			descriptionIdsResolved = true;
			return true;
		}

		DestinationKind ClassifySelectedPin(void* selectedPin) noexcept
		{
			if (!selectedPin || !EnsureDescriptionIds())
			{
				return DestinationKind::None;
			}
			const std::uint32_t descriptionId =
				ReadUnaligned<std::uint32_t>(selectedPin, PinDescriptionIdOffset);
			return ClassifyDescriptionId(descriptionId, vehicleCallInDescriptionId,
				helipadDescriptionId, disguiseBoothDescriptionId);
		}

		bool PassesNativeSafetyGates(DestinationKind kind) noexcept
		{
			// Reject unrelated and disabled pin families before crossing into game
			// code. Besides avoiding unnecessary native calls while the map redraws,
			// this makes the exact catalog/options policy the outer trust boundary.
			if (!IsKindEnabled(kind, configuredOptions))
			{
				return false;
			}
			if (!isCheatActive || !isFastTravelLocked || !superFastTravelDescriptor)
			{
				return false;
			}
			return ShouldOffer(kind, configuredOptions,
				isCheatActive(superFastTravelDescriptor) != 0, isFastTravelLocked(),
				lcu_free_run::IsAnySideMissionActive());
		}

		std::string_view ReadSelectedPinName(void* controller) noexcept
		{
			if (!controller)
			{
				return {};
			}

			const std::uint16_t storedLength = ReadUnaligned<std::uint16_t>(controller,
				ControllerSelectedNameLengthOffset);
			const char* name = ReadUnaligned<const char*>(controller,
				ControllerSelectedNamePointerOffset);
			if (!name || storedLength == 0 || storedLength > ControllerInlineNameBufferSize)
			{
				return {};
			}

			// Most selection paths store the byte count without the terminator; the
			// ferry replacement path stores strlen+1. Accept both encodings so the
			// catalog comparison reflects the actual name rather than a storage detail.
			std::size_t length = storedLength;
			if (name[length - 1] == '\0')
			{
				--length;
			}
			return std::string_view(name, length);
		}

		std::string_view ReadPinString(void* pinData, std::size_t stringOffset) noexcept
		{
			if (!pinData)
			{
				return {};
			}

			// These strings use the same compact layout consumed by activation RVA
			// 0x228152: a 16-bit stored byte count at +0x02 and data pointer at +0x08.
			// The parser initializes an empty string with a one-byte null terminator,
			// so normalize both terminated and unterminated counts for comparisons.
			const std::uint16_t storedLength = ReadUnaligned<std::uint16_t>(pinData,
				stringOffset + NativeStringLengthOffset);
			const char* name = ReadUnaligned<const char*>(pinData,
				stringOffset + NativeStringPointerOffset);
			if (!name || storedLength == 0 || storedLength > ControllerInlineNameBufferSize)
			{
				return {};
			}
			std::size_t length = storedLength;
			if (name[length - 1] == '\0')
			{
				--length;
			}
			return std::string_view(name, length);
		}

		std::string_view ReadPinName(void* pinData) noexcept
		{
			return ReadPinString(pinData, PinNameStringOffset);
		}

		void __fastcall UpdateMapInfoPanelDetour(void* panel, void* selectedPin)
		{
			const DestinationKind kind = ClassifySelectedPin(selectedPin);
			if (!PassesNativeSafetyGates(kind))
			{
				originalUpdateMapInfoPanel(panel, selectedPin);
				return;
			}

			// Reusing the native train description sentinel makes the original routine
			// render FASTTRAVEL_HERE with the game's own control glyph and localization.
			// No menu, hotkey, or duplicate prompt implementation is introduced.
			ScopedDescriptionId promptOverride(selectedPin, nativeTrainDescriptionId);
			LogDiagnosticOnce(LoggedEligiblePrompt,
				"eligible extended pin received native fast-travel prompt");
			originalUpdateMapInfoPanel(panel, selectedPin);
		}

		bool IsEvent(void* event, const void* descriptor) noexcept
		{
			if (!event || !descriptor)
			{
				return false;
			}

			void* vtable = ReadUnaligned<void*>(event, 0);
			if (!vtable)
			{
				return false;
			}
			const IsEventType isEventType = ReadUnaligned<IsEventType>(vtable, sizeof(void*));
			return isEventType && isEventType(event, descriptor);
		}

		void __fastcall HandleMapEventDetour(void* controller, void* event, void* eventData)
		{
			bool extendSelectionAction = false;
			if (eventData && IsEvent(event, mapPinSelectionEventDescriptor))
			{
				LogDiagnosticOnce(LoggedSelectionEvent,
					"native map-pin selection event identified");

				void* pinNode = ReadUnaligned<void*>(eventData, SelectionPinNodeOffset);
				void* pinData = pinNode ? ReadUnaligned<void*>(pinNode, PinNodeDataOffset) : nullptr;
				const DestinationKind kind = ClassifySelectedPin(pinData);
				extendSelectionAction = PassesNativeSafetyGates(kind);
			}
			else if (eventData && IsEvent(event, mapPinActivationEventDescriptor))
			{
				LogDiagnosticOnce(LoggedActivationEvent,
					"native map-pin activation event reached map controller");

				// The event carries the outer map node. Activation RVA 0x228141 passes that
				// node directly to RVA 0x22D710, whose +0x20 field supplies the MapPins.txt
				// record. The separate +0x28 resolution is needed only when native code wants
				// the live inner pin and its linked world object.
				void* pinNode = ReadUnaligned<void*>(eventData, SelectionPinNodeOffset);
				void* pinData = pinNode ?
					ReadUnaligned<void*>(pinNode, PinNodeDataOffset) : nullptr;
				const DestinationKind descriptionKind = ClassifySelectedPin(pinData);
				if (descriptionKind != DestinationKind::None)
				{
					LogDiagnosticOnce(LoggedActivationDescriptionMatch,
						"activation pin matched an extended description family");
				}

				const std::string_view pinName = ReadPinName(pinData);
				char nameMessage[160] = {};
				const int printableLength = static_cast<int>(
					pinName.size() < 96 ? pinName.size() : 96);
				std::snprintf(nameMessage, sizeof(nameMessage),
					"activation pin name (%u bytes): %.*s",
					static_cast<unsigned int>(pinName.size()), printableLength,
					pinName.empty() ? "" : pinName.data());
				LogDiagnosticOnce(LoggedActivationPinName, nameMessage);

				const Destination* destination = FindDestination(pinName);
				if (destination)
				{
					LogDiagnosticOnce(LoggedActivationCatalogMatch,
						"activation pin name matched the exact destination catalog");
				}
				const bool eligibleActivation =
					destination && PassesNativeSafetyGates(destination->kind);
				if (eligibleActivation)
				{
					LogDiagnosticOnce(LoggedActivationSafetyMatch,
						"activation pin passed all extended safety gates");
					LogDiagnosticOnce(LoggedEligibleActivation,
						"eligible extended pin reached native activation event");
				}

				const std::uint32_t activationMode =
					ReadUnaligned<std::uint32_t>(eventData, 0x20);
				LogDiagnosticOnce(activationMode == 0 ?
					LoggedActivationModeZero : LoggedActivationModeOne,
					activationMode == 0 ?
					"extended activation used native mode zero" :
						"extended activation used nonzero native mode");

				void* resolvedPin = pinNode && resolveMapPin ? resolveMapPin(pinNode) : nullptr;
				void* linkedInterface = resolvedPin ?
					ReadUnaligned<void*>(resolvedPin, PinLinkedTravelObjectOffset) : nullptr;
				if (eligibleActivation && linkedInterface && gameModuleBase != 0)
				{
					// LookupPinPresentation calls slot +0x20 on this same interface to query
					// whether the pin is active. Reading the already-required vtable and that
					// slot is therefore type-safe, while treating the interface itself as the
					// larger travel-entity layout is not. RVAs let the offline disassembly
					// identify the concrete adapter and its supported accessors.
					void* vtable = ReadUnaligned<void*>(linkedInterface, 0);
					void* activeMethod = vtable ? ReadUnaligned<void*>(vtable, 0x20) : nullptr;
					const std::uintptr_t vtableAddress = reinterpret_cast<std::uintptr_t>(vtable);
					const std::uintptr_t activeMethodAddress =
						reinterpret_cast<std::uintptr_t>(activeMethod);
					char interfaceMessage[160] = {};
					std::snprintf(interfaceMessage, sizeof(interfaceMessage),
						"linked pin interface RVAs: vtable=0x%llX active=0x%llX",
						static_cast<unsigned long long>(vtableAddress - gameModuleBase),
						static_cast<unsigned long long>(activeMethodAddress - gameModuleBase));
					LogDiagnosticOnce(LoggedLinkedInterfaceType, interfaceMessage);
				}

				if (eligibleActivation && activationMode == 0)
				{
					const std::uint16_t pinNameLength = ReadUnaligned<std::uint16_t>(pinData,
						PinNameStringOffset + NativeStringLengthOffset);
					const char* pinNamePointer = ReadUnaligned<const char*>(pinData,
						PinNameStringOffset + NativeStringPointerOffset);
					{
						// Ordinary pins leave reference empty, so the unmodified native handler
						// copies an empty destination and never reaches BeginFastTravel. Supply
						// the exact catalog-validated pinName through that native read boundary;
						// the scoped object restores both fields before this detour returns.
						ScopedPinReference referenceOverride(pinData, pinNameLength, pinNamePointer);
						originalHandleMapEvent(controller, event, eventData);
					}

					if (FindDestination(ReadSelectedPinName(controller)))
					{
						LogDiagnosticOnce(LoggedActivationStoredName,
							"native activation stored the extended pin name");
					}
					else
					{
						LogDiagnosticOnce(LoggedActivationRejectedName,
							"native activation rejected extended pin before storing its name");
					}
					return;
				}
			}

			originalHandleMapEvent(controller, event, eventData);

			if (extendSelectionAction)
			{
				// The publisher at RVA 0x258990 reads this synchronous event payload only
				// after every subscriber returns. Byte 0x1C is the decisive handled/action
				// gate: without it, the publisher skips RVA 0x25B160 and never creates the
				// Button_Accept binding, regardless of bytes 0x1D and 0x1E. The native map
				// controller writes 0x1C back to false for non-train pins, so all three
				// bytes must be applied after the original subscriber has completed.
				const std::uint8_t actionAvailable = 1;
				const std::uint8_t fastTravelVisible = 1;
				const std::uint8_t primarySelectionPhase =
					ReadUnaligned<std::uint32_t>(eventData, SelectionActionModeOffset) == 0 ? 1 : 0;
				std::memcpy(static_cast<std::byte*>(eventData) + SelectionActionAvailableOffset,
					&actionAvailable, sizeof(actionAvailable));
				std::memcpy(static_cast<std::byte*>(eventData) + SelectionFastTravelVisibleOffset,
					&fastTravelVisible, sizeof(fastTravelVisible));
				std::memcpy(static_cast<std::byte*>(eventData) + SelectionFastTravelEnabledOffset,
					&primarySelectionPhase, sizeof(primarySelectionPhase));
				if (primarySelectionPhase != 0)
				{
					LogDiagnosticOnce(LoggedSelectionPrimaryPhase,
						"extended action gate applied for primary pin selection");
				}
				else
				{
					LogDiagnosticOnce(LoggedSelectionConfirmationPhase,
						"extended action gate applied for confirmation request");
				}
			}
		}

		void __fastcall ShowFastTravelPresentationDetour(void* mapUi, void* pinNode,
			bool fastTravelVisible, bool primarySelectionPhase)
		{
			void* resolvedPin = pinNode && resolveMapPin ? resolveMapPin(pinNode) : nullptr;
			void* pinData = resolvedPin ? ReadUnaligned<void*>(resolvedPin, PinNodeDataOffset) : nullptr;
			if (ClassifySelectedPin(pinData) != DestinationKind::None)
			{
				// RVA 0x258990 calls this routine only after the selection payload's 0x1C
				// gate succeeds. Separate phase messages distinguish the initial map-pin
				// presentation from the second event that must create Button_Accept.
				if (primarySelectionPhase)
				{
					LogDiagnosticOnce(LoggedPresentationPrimaryPhase,
						"native presentation routine reached for primary pin selection");
				}
				else
				{
					LogDiagnosticOnce(LoggedPresentationConfirmationPhase,
						"native presentation routine reached for confirmation request");
				}
			}

			originalShowFastTravelPresentation(mapUi, pinNode, fastTravelVisible,
				primarySelectionPhase);
		}

		void* __fastcall LookupPinPresentationDetour(void* registry, void* pinNode)
		{
			void* nativePresentation = originalLookupPinPresentation(registry, pinNode);
			if (!nativePresentation || !registry || !pinNode || !resolveMapPin)
			{
				return nativePresentation;
			}

			void* resolvedPin = resolveMapPin(pinNode);
			void* pinData = resolvedPin ? ReadUnaligned<void*>(resolvedPin, PinNodeDataOffset) : nullptr;
			const DestinationKind kind = ClassifySelectedPin(pinData);
			if (!PassesNativeSafetyGates(kind))
			{
				return nativePresentation;
			}

			// RVA 0x2592B0 searches this native registry by the pin category stored in
			// its presentation data and returns &rows[index]. The custom category rows
			// contain their ordinary map actions but no FastTravel accept action. Reuse
			// the existing FastTravelTrain row for this one synchronous presentation
			// lookup, leaving both the selected pin and registry unmodified. The category
			// value is the executable's case-insensitive FNV-1 hash of "FastTravelTrain"
			// (the same hash initialized at RVA 0x2319D6).
			const std::uint32_t rowCount =
				ReadUnaligned<std::uint32_t>(registry, PresentationRegistryCountOffset);
			for (std::uint32_t index = 0; index < rowCount; ++index)
			{
				std::byte* row = static_cast<std::byte*>(registry) +
					PresentationRegistryFirstRowOffset +
					static_cast<std::size_t>(index) * PresentationRegistryRowSize;
				if (ReadUnaligned<std::uint32_t>(row, PresentationRegistryCategoryOffset) ==
					FastTravelTrainCategoryHash)
				{
					LogDiagnosticOnce(LoggedTrainPresentationConfig,
						"native FastTravelTrain presentation row selected for extended pin");
					return row;
				}
			}

			// A supported executable should always register FastTravelTrain. Failing
			// closed preserves the pin's ordinary presentation if that invariant changes.
			return nativePresentation;
		}

		void __fastcall BeginFastTravelDetour(void* controller, void* player)
		{
			if (FindDestination(ReadSelectedPinName(controller)))
			{
				LogDiagnosticOnce(LoggedBeginTravel,
					"extended pin reached native map-close travel start");
			}
			originalBeginFastTravel(controller, player);
		}

		void __fastcall DispatchFastTravelDetour(void* controller)
		{
			const std::string_view selectedName = ReadSelectedPinName(controller);
			const Destination* destination = FindDestination(selectedName);
			if (!destination)
			{
				// Train and ferry names never enter the extended catalog, preserving their
				// byte-for-byte native dispatch path.
				originalDispatchFastTravel(controller);
				return;
			}

			if (!PassesNativeSafetyGates(destination->kind))
			{
				// A mission or travel lock can begin after the prompt was drawn. Suppress a
				// stale extended selection rather than initiating a transition from unsafe
				// state; the surrounding native routine has already closed the city map.
				return;
			}

			LogDiagnosticOnce(LoggedDispatch,
				"extended FastTravelSelected event reached final dispatcher");
			LogDowntownBoothLevelDefinitionDiagnostic(selectedName);

			const std::uint32_t playerIndex = ReadUnaligned<std::uint32_t>(controller,
				ControllerPlayerIndexOffset);
			// Preserve the native confirmation event even though custom names have no
			// transport subscriber. It remains responsible for closing the map and any
			// ordinary presentation-side cleanup before the update hook takes ownership.
			originalDispatchFastTravel(controller);

			if (playerIndex <= 1 && transitionState.Begin(GetTickCount64()))
			{
				// FindDestination returns an address in the process-lifetime constexpr
				// catalog. Retaining this pointer is intentionally different from retaining
				// controller, map-pin, locator, or world pointers invalidated by map close or
				// asynchronous streaming.
				transitionDestination = destination;
				transitionPlayerIndex = playerIndex;
				LogDiagnosticOnce(LoggedTransitionQueued,
					"extended destination transition queued on the world-update hook");
			}
		}

		void __fastcall JobSystemManagerLoadDetour(void* jobSystem,
			void* resourceObject)
		{
			// Keep this already-proven trampoline behavior unchanged while the mutating
			// prototype is active. Its former one-shot ownership diagnostic has served its
			// purpose; bit 20 now records the more actionable locator hierarchy at timeout.
			originalJobSystemManagerLoad(jobSystem, resourceObject);
		}

		void __fastcall HandleStreamingAreaEventDetour(void* manager, void* eventData,
			void* eventResult)
		{
			originalHandleStreamingAreaEvent(manager, eventData, eventResult);
			if (!manager)
			{
				return;
			}

			void* vtable = ReadUnaligned<void*>(manager, 0);
			if (reinterpret_cast<std::uintptr_t>(vtable) - gameModuleBase ==
				StreamingAreaManagerVtableRva)
			{
				// Ordinary area events occur before an extended request and provide the
				// only direct owner pointer for this manager. Retention is paired with the
				// deleting-destructor detour below, so the update hook never polls a manager
				// after native lifetime has ended.
				InterlockedExchangePointer(
					reinterpret_cast<PVOID volatile*>(&cachedStreamingAreaManager), manager);
			}
		}

		void* __fastcall DestroyStreamingAreaManagerDetour(void* manager,
			std::uint32_t deleteFlags)
		{
			if (manager)
			{
				// Clear only when the cached identity still matches this object. A new city
				// context may already have published its replacement on another event.
				InterlockedCompareExchangePointer(
					reinterpret_cast<PVOID volatile*>(&cachedStreamingAreaManager),
					nullptr, manager);
			}
			return originalDestroyStreamingAreaManager(manager, deleteFlags);
		}

		void __fastcall UpdateWorldSystemsDetour(void* controller, void* activeCharacter,
			int* updateResult)
		{
			// Caller RVAs 0xA48260 and 0xA48331 prove that RDX is the active character
			// from owner +0xBB0, not a WorldLevel pointer. The transition does not retain
			// that borrowed argument; native work completes first, then every required
			// player object is reacquired through the established accessor.
			originalUpdateWorldSystems(controller, activeCharacter, updateResult);
			if (transitionState.Phase() != TransitionPhase::Idle)
			{
				ExecuteTransitionCommand(transitionState.Advance(ObserveTransition()));
			}
		}
	}

	MH_STATUS PrepareHooks(std::uintptr_t moduleBase, const Options& options)
	{
		configuredOptions = options;
		gameModuleBase = moduleBase;
		if (!configuredOptions.enabled)
		{
			return MH_OK;
		}

		resolveLocalizationKey = reinterpret_cast<ResolveLocalizationKey>(
			moduleBase + ResolveLocalizationKeyRva);
		resolveMapPin = reinterpret_cast<ResolveMapPin>(moduleBase + ResolveMapPinRva);
		isCheatActive = reinterpret_cast<IsCheatActive>(moduleBase + IsCheatActiveRva);
		isFastTravelLocked = reinterpret_cast<IsFastTravelLocked>(
			moduleBase + IsFastTravelLockedRva);
		unwrapLocatorRoot = reinterpret_cast<UnwrapLocatorRoot>(
			moduleBase + UnwrapLocatorRootRva);
		resolveGizmo = reinterpret_cast<ResolveGizmo>(moduleBase + ResolveGizmoRva);
		getGizmoChild = reinterpret_cast<GetGizmoChild>(moduleBase + GetGizmoChildRva);
		ensureStreamingLevel = reinterpret_cast<EnsureStreamingLevel>(
			moduleBase + EnsureStreamingLevelRva);
		lookupLevelDefinition = reinterpret_cast<LookupLevelDefinition>(
			moduleBase + LookupLevelDefinitionRva);
		resolveLoadableLeaf = reinterpret_cast<ResolveLoadableLeaf>(
			moduleBase + ResolveLoadableLeafRva);
		getStreamingManager = reinterpret_cast<GetStreamingManager>(
			moduleBase + GetStreamingManagerRva);
		setWorldEnabled = reinterpret_cast<SetWorldEnabled>(
			moduleBase + SetWorldEnabledRva);
		requestStreamingWorld = reinterpret_cast<RequestStreamingWorld>(
			moduleBase + RequestStreamingWorldRva);
		getActivePlayer = reinterpret_cast<GetActivePlayer>(moduleBase + GetActivePlayerRva);
		setCharacterPosition = reinterpret_cast<SetCharacterPosition>(
			moduleBase + SetCharacterPositionRva);
		setCharacterDirection = reinterpret_cast<SetCharacterDirection>(
			moduleBase + SetCharacterDirectionRva);
		setCharacterOverride = reinterpret_cast<SetCharacterOverride>(
			moduleBase + SetCharacterOverrideRva);
		resetCharacterController = reinterpret_cast<ResetCharacterController>(
			moduleBase + ResetCharacterControllerRva);
		acquireTravelLock = reinterpret_cast<AcquireTravelLock>(
			moduleBase + AcquireTravelLockRva);
		releaseTravelLock = reinterpret_cast<ReleaseTravelLock>(
			moduleBase + ReleaseTravelLockRva);
		selectFadeStage = reinterpret_cast<SelectFadeStage>(moduleBase + SelectFadeStageRva);
		startFade = reinterpret_cast<StartFade>(moduleBase + StartFadeRva);
		setFadeAmount = reinterpret_cast<SetFadeAmount>(moduleBase + SetFadeAmountRva);
		getFadeAmount = reinterpret_cast<GetFadeAmount>(moduleBase + GetFadeAmountRva);
		areStreamingAreasReady = reinterpret_cast<AreStreamingAreasReady>(
			moduleBase + AreStreamingAreasReadyRva);
		superFastTravelDescriptor = reinterpret_cast<const void*>(
			moduleBase + SuperFastTravelDescriptorRva);
		mapPinSelectionEventDescriptor = reinterpret_cast<const void*>(
			moduleBase + MapPinSelectionEventDescriptorRva);
		mapPinActivationEventDescriptor = reinterpret_cast<const void*>(
			moduleBase + MapPinActivationEventDescriptorRva);

		hookTargets[0] = reinterpret_cast<void*>(moduleBase + UpdateMapInfoPanelRva);
		MH_STATUS status = MH_CreateHook(hookTargets[0],
			reinterpret_cast<void*>(&UpdateMapInfoPanelDetour),
			reinterpret_cast<void**>(&originalUpdateMapInfoPanel));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 1;

		hookTargets[1] = reinterpret_cast<void*>(moduleBase + HandleMapEventRva);
		status = MH_CreateHook(hookTargets[1],
			reinterpret_cast<void*>(&HandleMapEventDetour),
			reinterpret_cast<void**>(&originalHandleMapEvent));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 2;

		hookTargets[2] = reinterpret_cast<void*>(moduleBase + LookupPinPresentationRva);
		status = MH_CreateHook(hookTargets[2],
			reinterpret_cast<void*>(&LookupPinPresentationDetour),
			reinterpret_cast<void**>(&originalLookupPinPresentation));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 3;

		hookTargets[3] = reinterpret_cast<void*>(moduleBase + ShowFastTravelPresentationRva);
		status = MH_CreateHook(hookTargets[3],
			reinterpret_cast<void*>(&ShowFastTravelPresentationDetour),
			reinterpret_cast<void**>(&originalShowFastTravelPresentation));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 4;

		hookTargets[4] = reinterpret_cast<void*>(moduleBase + BeginFastTravelRva);
		status = MH_CreateHook(hookTargets[4],
			reinterpret_cast<void*>(&BeginFastTravelDetour),
			reinterpret_cast<void**>(&originalBeginFastTravel));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 5;

		hookTargets[5] = reinterpret_cast<void*>(moduleBase + DispatchFastTravelRva);
		status = MH_CreateHook(hookTargets[5],
			reinterpret_cast<void*>(&DispatchFastTravelDetour),
			reinterpret_cast<void**>(&originalDispatchFastTravel));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 6;

		hookTargets[6] = reinterpret_cast<void*>(moduleBase + JobSystemManagerLoadRva);
		status = MH_CreateHook(hookTargets[6],
			reinterpret_cast<void*>(&JobSystemManagerLoadDetour),
			reinterpret_cast<void**>(&originalJobSystemManagerLoad));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 7;

		hookTargets[7] = reinterpret_cast<void*>(moduleBase + UpdateWorldSystemsRva);
		status = MH_CreateHook(hookTargets[7],
			reinterpret_cast<void*>(&UpdateWorldSystemsDetour),
			reinterpret_cast<void**>(&originalUpdateWorldSystems));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 8;

		hookTargets[8] = reinterpret_cast<void*>(
			moduleBase + HandleStreamingAreaEventRva);
		status = MH_CreateHook(hookTargets[8],
			reinterpret_cast<void*>(&HandleStreamingAreaEventDetour),
			reinterpret_cast<void**>(&originalHandleStreamingAreaEvent));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 9;

		hookTargets[9] = reinterpret_cast<void*>(
			moduleBase + DestroyStreamingAreaManagerRva);
		status = MH_CreateHook(hookTargets[9],
			reinterpret_cast<void*>(&DestroyStreamingAreaManagerDetour),
			reinterpret_cast<void**>(&originalDestroyStreamingAreaManager));
		if (status == MH_OK)
		{
			hookCount = 10;
		}
		return status;
	}

	MH_STATUS EnableHooks()
	{
		for (std::size_t index = 0; index < hookCount; ++index)
		{
			const MH_STATUS status = MH_EnableHook(hookTargets[index]);
			if (status != MH_OK)
			{
				return status;
			}
		}
		return MH_OK;
	}

	void ReleaseHooks() noexcept
	{
		originalUpdateMapInfoPanel = nullptr;
		originalHandleMapEvent = nullptr;
		originalLookupPinPresentation = nullptr;
		originalShowFastTravelPresentation = nullptr;
		originalBeginFastTravel = nullptr;
		originalDispatchFastTravel = nullptr;
		originalJobSystemManagerLoad = nullptr;
		originalUpdateWorldSystems = nullptr;
		originalHandleStreamingAreaEvent = nullptr;
		originalDestroyStreamingAreaManager = nullptr;
		areStreamingAreasReady = nullptr;
		resolveLocalizationKey = nullptr;
		resolveMapPin = nullptr;
		isCheatActive = nullptr;
		isFastTravelLocked = nullptr;
		unwrapLocatorRoot = nullptr;
		resolveGizmo = nullptr;
		getGizmoChild = nullptr;
		ensureStreamingLevel = nullptr;
		lookupLevelDefinition = nullptr;
		resolveLoadableLeaf = nullptr;
		getStreamingManager = nullptr;
		setWorldEnabled = nullptr;
		requestStreamingWorld = nullptr;
		getActivePlayer = nullptr;
		setCharacterPosition = nullptr;
		setCharacterDirection = nullptr;
		setCharacterOverride = nullptr;
		resetCharacterController = nullptr;
		acquireTravelLock = nullptr;
		releaseTravelLock = nullptr;
		selectFadeStage = nullptr;
		startFade = nullptr;
		setFadeAmount = nullptr;
		getFadeAmount = nullptr;
		superFastTravelDescriptor = nullptr;
		mapPinSelectionEventDescriptor = nullptr;
		mapPinActivationEventDescriptor = nullptr;
		configuredOptions = {};
		nativeTrainDescriptionId = 0;
		vehicleCallInDescriptionId = 0;
		helipadDescriptionId = 0;
		disguiseBoothDescriptionId = 0;
		descriptionIdsResolved = false;
		transitionState = {};
		transitionDestination = nullptr;
		transitionPlayerIndex = 0;
		transitionLockOwner = 0;
		transitionForceBitOwned = false;
		transitionEnableOwned = false;
		transitionFadeOwned = false;
		transitionAiOverrideOwned = false;
		transitionPlacementCommitted = false;
		transitionWorldIdentity = nullptr;
		retainedDowntownWorldIdentity = nullptr;
		retainedDowntownEnableOwned = false;
		retainedDowntownForceBitOwned = false;
		InterlockedExchange(&transitionSpatialReadinessArmed, 0);
		InterlockedExchange(&transitionSpatialReady, 0);
		InterlockedExchangePointer(
			reinterpret_cast<PVOID volatile*>(&cachedStreamingAreaManager), nullptr);
		InterlockedExchange(&diagnosticLogMask, 0);
		gameModuleBase = 0;
		hookTargets.fill(nullptr);
		hookCount = 0;
	}
}
