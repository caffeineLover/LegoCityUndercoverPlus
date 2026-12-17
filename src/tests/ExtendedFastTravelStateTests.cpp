#include "../game/ExtendedFastTravelState.h"

#include <iostream>
#include <stdexcept>

namespace
{
	void Check(bool condition, const char* message)
	{
		if (!condition)
		{
			throw std::runtime_error(message);
		}
	}
}

int main()
{
	using namespace lcu_fast_travel;

	Check(DestinationCount() == 46, "the catalog contains every supported map pin");
	Check(DestinationCount(DestinationKind::VehicleCallIn) == 20,
		"the catalog contains all vehicle call-in points");
	Check(DestinationCount(DestinationKind::Helipad) == 9,
		"the catalog contains all helipads");
	Check(DestinationCount(DestinationKind::DisguiseBooth) == 17,
		"the catalog contains all disguise booths");

	const Destination* unusualCase = FindDestination("VDCar_NY_LCX_2103_Vehdrop");
	Check(unusualCase && unusualCase->kind == DestinationKind::VehicleCallIn,
		"the shipped lowercase Vehdrop spelling is preserved");
	Check(!FindDestination("VDCar_NY_LCX_2103_VehDrop"),
		"an invented case-normalized pin name fails closed");
	Check(!FindDestination("FastTravelFerry_DTE_2320"),
		"native ferry destinations never enter the extended catalog");
	Check(!FindDestination("FastTravelTrain_DT_2125"),
		"native train destinations never enter the extended catalog");
	Check(!FindDestination("BreakBuild_SF_RD_0922_VehDrop"),
		"unconstructed discovery markers are not eligible destinations");

	constexpr std::uint32_t VehicleId = 0x100;
	constexpr std::uint32_t HelipadId = 0x200;
	constexpr std::uint32_t BoothId = 0x300;
	Check(ClassifyDescriptionId(VehicleId, VehicleId, HelipadId, BoothId) ==
		DestinationKind::VehicleCallIn, "vehicle descriptions classify correctly");
	Check(ClassifyDescriptionId(HelipadId, VehicleId, HelipadId, BoothId) ==
		DestinationKind::Helipad, "helipad descriptions classify correctly");
	Check(ClassifyDescriptionId(BoothId, VehicleId, HelipadId, BoothId) ==
		DestinationKind::DisguiseBooth, "booth descriptions classify correctly");
	Check(ClassifyDescriptionId(0x400, VehicleId, HelipadId, BoothId) ==
		DestinationKind::None, "unrelated map pins fail closed");

	Options options;
	Check(!ShouldOffer(DestinationKind::VehicleCallIn, options, true, false, false),
		"the opt-in master setting gates the feature");
	options.enabled = true;
	Check(ShouldOffer(DestinationKind::VehicleCallIn, options, true, false, false),
		"an enabled destination passes all clear safety gates");
	Check(!ShouldOffer(DestinationKind::VehicleCallIn, options, false, false, false),
		"Super Fast Travel remains required");
	Check(!ShouldOffer(DestinationKind::VehicleCallIn, options, true, true, false),
		"the native fast-travel lock blocks the prompt");
	Check(!ShouldOffer(DestinationKind::VehicleCallIn, options, true, false, true),
		"an active side mission blocks the prompt");
	options.helipads = false;
	Check(!ShouldOffer(DestinationKind::Helipad, options, true, false, false),
		"per-kind options gate only their own destination family");
	Check(ShouldOffer(DestinationKind::DisguiseBooth, options, true, false, false),
		"disabling helipads does not disable booths");

	std::cout << "ExtendedFastTravelStateTests passed\n";
	return 0;
}
