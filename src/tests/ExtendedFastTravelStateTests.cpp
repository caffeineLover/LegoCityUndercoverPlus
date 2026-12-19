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

	TransitionState transition;
	Check(transition.Begin(1000), "an idle transition accepts its first request");
	Check(!transition.Begin(1001), "a live transition rejects re-entry");
	TransitionObservation observation;
	observation.nowMilliseconds = 1000;
	Check(transition.Advance(observation) ==
		TransitionCommand::StartOwnedTransition,
		"the first update requests native lock, load, and fade ownership once");
	Check(transition.Advance(observation) == TransitionCommand::None,
		"the start command is not repeated while native work is pending");
	observation.screenBlack = true;
	observation.destinationFullyLoaded = true;
	observation.arrivalResolved = true;
	observation.playersReady = true;
	observation.nowMilliseconds = 1200;
	Check(transition.Advance(observation) ==
		TransitionCommand::PlacePlayersFirstPass,
		"ready native state starts the first placement pass");
	Check(transition.HasMovedPlayers(),
		"the state records that rollback to the origin is no longer safe");
	observation.nowMilliseconds = 1449;
	Check(transition.Advance(observation) == TransitionCommand::None,
		"the second placement waits for the complete settling interval");
	observation.nowMilliseconds = 1450;
	Check(transition.Advance(observation) ==
		TransitionCommand::PlacePlayersSecondPass,
		"the second placement revalidates all borrowed native objects");
	Check(transition.Advance(observation) == TransitionCommand::StartFadeIn,
		"successful placement starts the owned fade-in");
	Check(transition.Advance(observation) == TransitionCommand::None,
		"cleanup waits while the screen remains black");
	observation.screenBlack = false;
	Check(transition.Advance(observation) == TransitionCommand::None,
		"cleanup waits while fade-in is still between black and clear");
	observation.screenClear = true;
	Check(transition.Advance(observation) ==
		TransitionCommand::CleanupOwnedTransition,
		"a clear screen releases every resource owned by the transition");
	Check(transition.Phase() == TransitionPhase::Idle,
		"successful cleanup returns the controller to idle");

	TransitionState timeout;
	Check(timeout.Begin(2000, 100), "a timeout test starts normally");
	observation = {};
	observation.nowMilliseconds = 2000;
	Check(timeout.Advance(observation) == TransitionCommand::StartOwnedTransition,
		"the timeout test takes ownership before waiting");
	observation.nowMilliseconds = 2100;
	Check(timeout.Advance(observation) ==
		TransitionCommand::CleanupOwnedTransition,
		"a finite deadline cleans up an unready destination");
	Check(!timeout.HasMovedPlayers(),
		"a pre-placement timeout leaves the player at the origin");

	TransitionState cancelled;
	Check(cancelled.Begin(3000), "a cancellation test starts normally");
	observation = {};
	observation.nowMilliseconds = 3000;
	Check(cancelled.Advance(observation) == TransitionCommand::StartOwnedTransition,
		"the cancellation test enters the owned phase");
	cancelled.Cancel();
	Check(cancelled.Advance(observation) ==
		TransitionCommand::CleanupOwnedTransition,
		"cancellation shares the balanced cleanup command");
	Check(cancelled.Advance(observation) == TransitionCommand::None,
		"cleanup is emitted exactly once");

	TransitionState invalidTimeout;
	Check(!invalidTimeout.Begin(0, 0), "a zero timeout fails closed");

	std::cout << "ExtendedFastTravelStateTests passed\n";
	return 0;
}
