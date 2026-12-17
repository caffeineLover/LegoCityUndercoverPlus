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
	};

	// The catalog contains only the active destination pin names from MapPins.txt.
	// BreakBuild pins are intentionally absent: the game replaces those discovery
	// markers with these pins only after construction reaches save state 2.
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
}
