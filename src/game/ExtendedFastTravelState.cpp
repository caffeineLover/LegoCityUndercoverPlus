#include "ExtendedFastTravelState.h"

#include <array>

namespace lcu_fast_travel
{
	namespace
	{
		// Names and case come directly from GAME4.DAT/gui/ui_settings/MapPins.txt.
		// Arrival transforms are composed from GAME5's per-placement .giz transform
		// and a safe local point in the corresponding GAME4 builder. Vehicle and
		// helipad arrivals use the builder's completed-object pickup position, which is
		// authored on walkable ground beside the pad rather than at its vehicle spawn
		// center. Booth arrivals use DisguiseBooth_out, the native booth-exit locator.
		// docs/extended-fast-travel.md records the composition formula and source files.
		// LCX_2103 deliberately preserves the shipped lowercase "Vehdrop" spelling.
		constexpr std::array<Destination, 46> Destinations =
		{{
			{ "VDCar_IS_SC_3222_VehDrop", DestinationKind::VehicleCallIn,
				537.953597f, 4.648364f, -221.731767f, 22028 },
			{ "VDCar_NY_BE_2310_VehDrop", DestinationKind::VehicleCallIn,
				259.838871f, 2.592321f, 140.945800f, 49152 },
			{ "VDCar_NY_CT_1717_VehDrop", DestinationKind::VehicleCallIn,
				66.870579f, 2.209051f, -81.433623f, 16384 },
			{ "VDCar_NY_DT_1924_VehDrop", DestinationKind::VehicleCallIn,
				115.397610f, 3.286635f, -280.606933f, 16384 },
			{ "VDCar_NY_DT_2124_VehDrop", DestinationKind::VehicleCallIn,
				208.356422f, 1.953480f, -266.338949f, 54252 },
			{ "VDCar_NY_DTE_2321_VehDrop", DestinationKind::VehicleCallIn,
				251.931576f, 2.294750f, -190.033145f, 53706 },
			{ "VDCar_NY_DTW_1820_VehDrop", DestinationKind::VehicleCallIn,
				107.722920f, 2.356250f, -175.472364f, 13472 },
			{ "VDCar_NY_LCX_1805_VehDrop", DestinationKind::VehicleCallIn,
				110.768177f, 2.023305f, 270.018586f, 16384 },
			{ "VDCar_NY_LCX_2103_Vehdrop", DestinationKind::VehicleCallIn,
				185.714465f, 1.983237f, 326.947685f, 11288 },
			{ "VDCar_NY_LI_2315_VehDrop", DestinationKind::VehicleCallIn,
				260.107894f, 2.911045f, -7.855524f, 46426 },
			{ "VDCar_NY_LI_2318_VehDrop", DestinationKind::VehicleCallIn,
				263.822123f, 2.256611f, -109.366703f, 57894 },
			{ "VDCar_NY_TS_1712_VehDrop", DestinationKind::VehicleCallIn,
				76.677982f, 2.206915f, 71.154732f, 36964 },
			{ "VDCar_NY_UT_1503_VehDrop", DestinationKind::VehicleCallIn,
				21.584651f, 1.862012f, 343.229557f, 32768 },
			{ "VDCar_NY_UT_1606_VehDrop", DestinationKind::VehicleCallIn,
				41.802932f, 1.862012f, 245.892284f, 0 },
			{ "VDCar_SF_DO_0815_VehDrop", DestinationKind::VehicleCallIn,
				-178.306694f, 1.281960f, -21.635704f, 6188 },
			{ "VDCar_SF_DO_0918_VehDrop", DestinationKind::VehicleCallIn,
				-173.089284f, 6.195793f, -109.541356f, 24030 },
			{ "VDCar_SF_RD_0922_VehDrop", DestinationKind::VehicleCallIn,
				-174.559140f, 3.525070f, -225.411247f, 57344 },
			{ "VDCar_WI_FL_0705_VehDrop", DestinationKind::VehicleCallIn,
				-225.945800f, 13.623992f, 287.972416f, 32768 },
			{ "VDCar_WI_FL_0708_VehDrop", DestinationKind::VehicleCallIn,
				-213.529330f, 5.267162f, 200.269247f, 16926 },
			{ "VDCar_WI_FO_0902_VehDrop", DestinationKind::VehicleCallIn,
				-173.454157f, 14.892472f, 382.995783f, 32040 },
			{ "VDHeli_IS_PI_1426_HeliPad", DestinationKind::Helipad,
				-9.330523f, 7.267114f, -335.035552f, 57344 },
			{ "VDHeli_IS_SC_3423_HeliPad", DestinationKind::Helipad,
				590.871701f, 17.223138f, -244.008350f, 32768 },
			{ "VDHeli_NY_DTW_1722_HeliPad", DestinationKind::Helipad,
				70.256250f, 5.991362f, -209.778220f, 56618 },
			{ "VDHeli_NY_LCX_1903_HeliPad", DestinationKind::Helipad,
				147.110284f, 5.067865f, 332.774693f, 7098 },
			{ "VDHeli_NY_MT_2413", DestinationKind::Helipad,
				289.133322f, 19.307079f, 39.353790f, 30394 },
			{ "VDHeli_NY_TS_1712", DestinationKind::Helipad,
				64.504424f, 16.076248f, 64.070868f, 58240 },
			{ "VDHeli_SF_DO_0917_HeliPad", DestinationKind::Helipad,
				-165.652601f, 7.421138f, -69.173968f, 60986 },
			{ "VDHeli_SF_RD_0822_HeliPad", DestinationKind::Helipad,
				-185.143887f, 8.000664f, -220.516018f, 0 },
			{ "VDHeli_WI_FO_0803_HeliPad", DestinationKind::Helipad,
				-205.560696f, 16.002630f, 346.769840f, 0 },
			{ "DisguiseBooth_IS_LI_1213", DestinationKind::DisguiseBooth,
				-82.886962f, 1.272404f, 40.524355f, 14848 },
			{ "DisguiseBooth_IS_PI_1525", DestinationKind::DisguiseBooth,
				22.393511f, 1.016127f, -317.695496f, 62180 },
			{ "DisguiseBooth_IS_SC_3022", DestinationKind::DisguiseBooth,
				478.061554f, 0.828584f, -229.747421f, 29412 },
			{ "DisguiseBooth_NY_BE_2310", DestinationKind::DisguiseBooth,
				267.104675f, 2.395273f, 121.245827f, 29412 },
			{ "DisguiseBooth_NY_CP_1710", DestinationKind::DisguiseBooth,
				73.990148f, 0.716333f, 131.582914f, 29046 },
			{ "DisguiseBooth_NY_CT_1818", DestinationKind::DisguiseBooth,
				111.685349f, 2.029769f, -92.593735f, 29412 },
			{ "DisguiseBooth_NY_DT_2025", DestinationKind::DisguiseBooth,
				167.264507f, 2.311178f, -312.582525f, 1194 },
			{ "DisguiseBooth_NY_DTE_2321", DestinationKind::DisguiseBooth,
				246.085648f, 2.050909f, -185.009705f, 62180 },
			{ "DisguiseBooth_NY_DTW_1922", DestinationKind::DisguiseBooth,
				140.033736f, 3.875134f, -219.680514f, 35602 },
			{ "DisguiseBooth_NY_LCX_2005", DestinationKind::DisguiseBooth,
				154.008533f, 1.637018f, 292.074004f, 19218 },
			{ "DisguiseBooth_NY_LI_2416", DestinationKind::DisguiseBooth,
				275.640564f, 2.702910f, -57.814499f, 62180 },
			{ "DisguiseBooth_NY_TS_1714", DestinationKind::DisguiseBooth,
				61.934793f, 1.917329f, 8.282015f, 55990 },
			{ "DisguiseBooth_NY_UT_1605", DestinationKind::DisguiseBooth,
				33.399200f, 1.637013f, 279.509049f, 4836 },
			{ "DisguiseBooth_SF_DO_0918", DestinationKind::DisguiseBooth,
				-154.408377f, 5.069351f, -102.603642f, 3926 },
			{ "DisguiseBooth_SF_RD_1022", DestinationKind::DisguiseBooth,
				-145.051605f, 3.336434f, -225.369003f, 62180 },
			{ "DisguiseBooth_WI_FL_0707", DestinationKind::DisguiseBooth,
				-232.742915f, 5.042727f, 212.575240f, 64548 },
			{ "DisguiseBooth_WI_FO_0803", DestinationKind::DisguiseBooth,
				-200.158844f, 13.608097f, 357.956329f, 62180 }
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

	bool TransitionState::Begin(std::uint64_t nowMilliseconds,
		std::uint64_t timeoutMilliseconds) noexcept
	{
		if (phase != TransitionPhase::Idle || timeoutMilliseconds == 0)
		{
			return false;
		}

		phase = TransitionPhase::StartPending;
		movedPlayers = false;
		settleUntilMilliseconds = 0;
		deadlineMilliseconds = nowMilliseconds + timeoutMilliseconds;
		// Saturate the deadline if unsigned addition wrapped. A wrapped deadline
		// would otherwise make a fresh request appear immediately expired.
		if (deadlineMilliseconds < nowMilliseconds)
		{
			deadlineMilliseconds = UINT64_MAX;
		}
		return true;
	}

	TransitionCommand TransitionState::Advance(
		const TransitionObservation& observation) noexcept
	{
		if (phase != TransitionPhase::Idle &&
			phase != TransitionPhase::CleanupPending &&
			TimedOut(observation.nowMilliseconds))
		{
			// Cleanup owns rollback policy. Before the first placement it leaves the
			// player at the origin; afterward it releases at the destination instead of
			// attempting an unsafe cross-city rollback into an unloaded world.
			phase = TransitionPhase::CleanupPending;
		}

		switch (phase)
		{
		case TransitionPhase::Idle:
			return TransitionCommand::None;

		case TransitionPhase::StartPending:
			phase = TransitionPhase::WaitingForArrival;
			return TransitionCommand::StartOwnedTransition;

		case TransitionPhase::WaitingForArrival:
			if (observation.screenBlack && observation.destinationFullyLoaded &&
				observation.arrivalResolved && observation.playersReady)
			{
				movedPlayers = true;
				settleUntilMilliseconds = observation.nowMilliseconds +
					DefaultSettleMilliseconds;
				if (settleUntilMilliseconds < observation.nowMilliseconds)
				{
					settleUntilMilliseconds = UINT64_MAX;
				}
				phase = TransitionPhase::WaitingForSettle;
				return TransitionCommand::PlacePlayersFirstPass;
			}
			return TransitionCommand::None;

		case TransitionPhase::WaitingForSettle:
			if (observation.nowMilliseconds >= settleUntilMilliseconds &&
				observation.destinationFullyLoaded && observation.arrivalResolved &&
				observation.playersReady)
			{
				phase = TransitionPhase::FadeInPending;
				return TransitionCommand::PlacePlayersSecondPass;
			}
			return TransitionCommand::None;

		case TransitionPhase::FadeInPending:
			phase = TransitionPhase::WaitingForClear;
			return TransitionCommand::StartFadeIn;

		case TransitionPhase::WaitingForClear:
			if (observation.screenClear)
			{
				phase = TransitionPhase::CleanupPending;
			}
			else
			{
				return TransitionCommand::None;
			}
			[[fallthrough]];

		case TransitionPhase::CleanupPending:
			phase = TransitionPhase::Idle;
			deadlineMilliseconds = 0;
			settleUntilMilliseconds = 0;
			return TransitionCommand::CleanupOwnedTransition;
		}

		return TransitionCommand::None;
	}

	void TransitionState::Cancel() noexcept
	{
		if (phase != TransitionPhase::Idle)
		{
			phase = TransitionPhase::CleanupPending;
		}
	}

	TransitionPhase TransitionState::Phase() const noexcept
	{
		return phase;
	}

	bool TransitionState::HasMovedPlayers() const noexcept
	{
		return movedPlayers;
	}

	bool TransitionState::TimedOut(std::uint64_t nowMilliseconds) const noexcept
	{
		return nowMilliseconds >= deadlineMilliseconds;
	}
}
