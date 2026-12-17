#include "ExtendedFastTravelState.h"

#include <array>

namespace lcu_fast_travel
{
	namespace
	{
		// Names and case come directly from GAME4.DAT/gui/ui_settings/MapPins.txt.
		// In particular, LCX_2103 uses the shipped "Vehdrop" spelling; normalizing it
		// would make the final selection fail closed even though the visible pin matched.
		constexpr std::array<Destination, 46> Destinations =
		{{
			{ "VDCar_IS_SC_3222_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_BE_2310_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_CT_1717_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_DT_1924_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_DT_2124_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_DTE_2321_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_DTW_1820_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_LCX_1805_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_LCX_2103_Vehdrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_LI_2315_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_LI_2318_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_TS_1712_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_UT_1503_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_NY_UT_1606_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_SF_DO_0815_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_SF_DO_0918_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_SF_RD_0922_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_WI_FL_0705_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_WI_FL_0708_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDCar_WI_FO_0902_VehDrop", DestinationKind::VehicleCallIn },
			{ "VDHeli_IS_PI_1426_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_IS_SC_3423_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_NY_DTW_1722_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_NY_LCX_1903_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_NY_MT_2413", DestinationKind::Helipad },
			{ "VDHeli_NY_TS_1712", DestinationKind::Helipad },
			{ "VDHeli_SF_DO_0917_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_SF_RD_0822_HeliPad", DestinationKind::Helipad },
			{ "VDHeli_WI_FO_0803_HeliPad", DestinationKind::Helipad },
			{ "DisguiseBooth_IS_LI_1213", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_IS_PI_1525", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_IS_SC_3022", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_BE_2310", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_CP_1710", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_CT_1818", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_DT_2025", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_DTE_2321", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_DTW_1922", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_LCX_2005", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_LI_2416", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_TS_1714", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_NY_UT_1605", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_SF_DO_0918", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_SF_RD_1022", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_WI_FL_0707", DestinationKind::DisguiseBooth },
			{ "DisguiseBooth_WI_FO_0803", DestinationKind::DisguiseBooth }
		}};
	}

	const Destination* FindDestination(std::string_view pinName) noexcept
	{
		for (const Destination& destination : Destinations)
		{
			if (destination.pinName == pinName)
			{
				return &destination;
			}
		}
		return nullptr;
	}

	std::size_t DestinationCount() noexcept
	{
		return Destinations.size();
	}

	std::size_t DestinationCount(DestinationKind kind) noexcept
	{
		std::size_t count = 0;
		for (const Destination& destination : Destinations)
		{
			if (destination.kind == kind)
			{
				++count;
			}
		}
		return count;
	}

	DestinationKind ClassifyDescriptionId(std::uint32_t descriptionId,
		std::uint32_t vehicleCallInId, std::uint32_t helipadId,
		std::uint32_t disguiseBoothId) noexcept
	{
		if (descriptionId == vehicleCallInId)
		{
			return DestinationKind::VehicleCallIn;
		}
		if (descriptionId == helipadId)
		{
			return DestinationKind::Helipad;
		}
		if (descriptionId == disguiseBoothId)
		{
			return DestinationKind::DisguiseBooth;
		}
		return DestinationKind::None;
	}

	bool IsKindEnabled(DestinationKind kind, const Options& options) noexcept
	{
		switch (kind)
		{
		case DestinationKind::VehicleCallIn:
			return options.vehicleCallIns;
		case DestinationKind::Helipad:
			return options.helipads;
		case DestinationKind::DisguiseBooth:
			return options.disguiseBooths;
		default:
			return false;
		}
	}

	bool ShouldOffer(DestinationKind kind, const Options& options,
		bool superFastTravelActive, bool nativeFastTravelLocked,
		bool sideMissionActive) noexcept
	{
		return options.enabled && IsKindEnabled(kind, options) &&
			superFastTravelActive && !nativeFastTravelLocked && !sideMissionActive;
	}
}
