#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace lcu_fast_travel
{
	enum class DestinationKind
	{
		None,
		VehicleCallIn,
		Helipad,
		DisguiseBooth
	};

	struct Options
	{
		bool enabled = false;
		bool vehicleCallIns = true;
		bool helipads = true;
		bool disguiseBooths = true;
	};

	struct Destination
	{
		std::string_view pinName;
		DestinationKind kind;
		float arrivalX;
		float arrivalY;
		float arrivalZ;
		std::uint16_t arrivalDirection;
	};

	// The catalog contains only active destination pin names from MapPins.txt and
	// authored on-foot transforms composed from the shipped placement and builder
	// resources. BreakBuild pins are intentionally absent: the game replaces those
	// discovery markers with these pins only after construction is complete.
	const Destination* FindDestination(std::string_view pinName) noexcept;
	std::size_t DestinationCount() noexcept;
	std::size_t DestinationCount(DestinationKind kind) noexcept;

	// The information panel exposes localization identifiers before it exposes the
	// stable pin name. These IDs uniquely identify the supported map-pin families
	// in the shipped MapPins.txt, while the final click is still checked against the
	// exact catalog above.
	DestinationKind ClassifyDescriptionId(std::uint32_t descriptionId,
		std::uint32_t vehicleCallInId, std::uint32_t helipadId,
		std::uint32_t disguiseBoothId) noexcept;

	bool IsKindEnabled(DestinationKind kind, const Options& options) noexcept;

	// The native map already decides whether a pin is active/selectable. These gates
	// add the mod's stricter policy: Super Fast Travel must be active, the global
	// native travel lock must be clear, and no CitySideMissions activity may be live.
	bool ShouldOffer(DestinationKind kind, const Options& options,
		bool superFastTravelActive, bool nativeFastTravelLocked,
		bool sideMissionActive) noexcept;

	// Native streaming completes asynchronously, so no map callback may wait for
	// it. This small deterministic state machine decides when the game-thread hook
	// should perform each bounded operation. The hook remains responsible for
	// validating native pointers and for applying every command to both active
	// players before reporting the next observation.
	enum class TransitionPhase
	{
		Idle,
		StartPending,
		WaitingForArrival,
		WaitingForSettle,
		FadeInPending,
		WaitingForClear,
		CleanupPending
	};

	enum class TransitionCommand
	{
		None,
		StartOwnedTransition,
		PlacePlayersFirstPass,
		PlacePlayersSecondPass,
		StartFadeIn,
		CleanupOwnedTransition
	};

	struct TransitionObservation
	{
		std::uint64_t nowMilliseconds = 0;
		bool screenBlack = false;
		bool screenClear = false;
		bool destinationFullyLoaded = false;
		bool arrivalResolved = false;
		bool playersReady = false;
	};

	class TransitionState
	{
	public:
		static constexpr std::uint64_t DefaultTimeoutMilliseconds = 15000;
		static constexpr std::uint64_t DefaultSettleMilliseconds = 250;

		// Begin captures only monotonic time. Native pointers deliberately remain in
		// the hook layer, where they can be reacquired and revalidated every frame.
		bool Begin(std::uint64_t nowMilliseconds,
			std::uint64_t timeoutMilliseconds = DefaultTimeoutMilliseconds) noexcept;

		// Advance emits at most one command. A command is never repeated on the next
		// frame because its phase transition occurs before this method returns.
		TransitionCommand Advance(const TransitionObservation& observation) noexcept;

		// Cancellation is converted to ordinary owned cleanup. This keeps focus loss,
		// shutdown, native-pointer loss, and synchronous command failure on the same
		// release path as a timeout.
		void Cancel() noexcept;

		TransitionPhase Phase() const noexcept;
		bool HasMovedPlayers() const noexcept;

	private:
		bool TimedOut(std::uint64_t nowMilliseconds) const noexcept;

		TransitionPhase phase = TransitionPhase::Idle;
		std::uint64_t deadlineMilliseconds = 0;
		std::uint64_t settleUntilMilliseconds = 0;
		bool movedPlayers = false;
	};
}
