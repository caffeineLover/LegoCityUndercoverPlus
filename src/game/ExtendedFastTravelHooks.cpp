#include "ExtendedFastTravelHooks.h"

#include "FreeRunTimerHooks.h"

#include <Windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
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
		constexpr std::uintptr_t DispatchFastTravelRva = 0x229900;
		constexpr std::uintptr_t ResolveLocalizationKeyRva = 0x2E2A50;
		constexpr std::uintptr_t IsCheatActiveRva = 0x7EFB40;
		constexpr std::uintptr_t IsFastTravelLockedRva = 0x2294C0;
		constexpr std::uintptr_t SuperFastTravelDescriptorRva = 0x1177828;

		constexpr std::size_t PinDescriptionIdOffset = 0x28;
		constexpr std::size_t ControllerSelectedNameLengthOffset = 0x2AA;
		constexpr std::size_t ControllerSelectedNamePointerOffset = 0x2B0;
		constexpr std::size_t ControllerInlineNameBufferSize = 0x40;

		using UpdateMapInfoPanel = void(__fastcall*)(void*, void*);
		using DispatchFastTravel = void(__fastcall*)(void*);
		using ResolveLocalizationKey = std::uint32_t(__fastcall*)(const char*);
		using IsCheatActive = int(__fastcall*)(const void*);
		using IsFastTravelLocked = bool(__fastcall*)();

		UpdateMapInfoPanel originalUpdateMapInfoPanel = nullptr;
		DispatchFastTravel originalDispatchFastTravel = nullptr;
		ResolveLocalizationKey resolveLocalizationKey = nullptr;
		IsCheatActive isCheatActive = nullptr;
		IsFastTravelLocked isFastTravelLocked = nullptr;
		const void* superFastTravelDescriptor = nullptr;
		Options configuredOptions;
		std::uint32_t nativeTrainDescriptionId = 0;
		std::uint32_t vehicleCallInDescriptionId = 0;
		std::uint32_t helipadDescriptionId = 0;
		std::uint32_t disguiseBoothDescriptionId = 0;
		bool descriptionIdsResolved = false;
		std::array<void*, 2> hookTargets{};
		std::size_t hookCount = 0;

		template<typename T>
		T ReadUnaligned(const void* object, std::size_t offset) noexcept
		{
			T value{};
			std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
			return value;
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
			originalUpdateMapInfoPanel(panel, selectedPin);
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

			// Diagnostic milestone: forward the exact registered pin name through the
			// native FastTravelSelected event. Static analysis proves this dispatch is
			// arbitrary-name capable, but an in-game run must establish whether any
			// native subscriber supplies streaming/arrival behavior for these pin types.
			// Until that evidence exists, this hook deliberately performs no coordinate
			// writes and does not synthesize completion or rewards.
			OutputDebugStringA("LCUP: forwarding an extended FastTravelSelected pin\n");
			originalDispatchFastTravel(controller);
		}
	}

	MH_STATUS PrepareHooks(std::uintptr_t moduleBase, const Options& options)
	{
		configuredOptions = options;
		if (!configuredOptions.enabled)
		{
			return MH_OK;
		}

		resolveLocalizationKey = reinterpret_cast<ResolveLocalizationKey>(
			moduleBase + ResolveLocalizationKeyRva);
		isCheatActive = reinterpret_cast<IsCheatActive>(moduleBase + IsCheatActiveRva);
		isFastTravelLocked = reinterpret_cast<IsFastTravelLocked>(
			moduleBase + IsFastTravelLockedRva);
		superFastTravelDescriptor = reinterpret_cast<const void*>(
			moduleBase + SuperFastTravelDescriptorRva);

		hookTargets[0] = reinterpret_cast<void*>(moduleBase + UpdateMapInfoPanelRva);
		MH_STATUS status = MH_CreateHook(hookTargets[0],
			reinterpret_cast<void*>(&UpdateMapInfoPanelDetour),
			reinterpret_cast<void**>(&originalUpdateMapInfoPanel));
		if (status != MH_OK)
		{
			return status;
		}
		hookCount = 1;

		hookTargets[1] = reinterpret_cast<void*>(moduleBase + DispatchFastTravelRva);
		status = MH_CreateHook(hookTargets[1],
			reinterpret_cast<void*>(&DispatchFastTravelDetour),
			reinterpret_cast<void**>(&originalDispatchFastTravel));
		if (status == MH_OK)
		{
			hookCount = 2;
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
		originalDispatchFastTravel = nullptr;
		resolveLocalizationKey = nullptr;
		isCheatActive = nullptr;
		isFastTravelLocked = nullptr;
		superFastTravelDescriptor = nullptr;
		configuredOptions = {};
		nativeTrainDescriptionId = 0;
		vehicleCallInDescriptionId = 0;
		helipadDescriptionId = 0;
		disguiseBoothDescriptionId = 0;
		descriptionIdsResolved = false;
		hookTargets.fill(nullptr);
		hookCount = 0;
	}
}
