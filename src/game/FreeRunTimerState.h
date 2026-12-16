#pragma once

#include "SideMissionActivityState.h"

namespace free_run
{
	class TimerState
	{
	public:
		TimerState(float multiplier, const side_mission::ActivityState& activityState);
		bool IsActive() const;
		bool IsUnlimited() const;

		// The native HUD counts real elapsed seconds. Durations are multiplied on
		// entry, then elapsed values are divided on exit so the script continues to
		// compare values in its original, unscaled time domain.
		float ScaleDuration(float seconds) const;
		float ScaleElapsed(float seconds) const;
		bool ShouldShowTimer(bool requestedVisibility) const;
		bool ShouldEnableLoudTick(bool requestedEnabled) const;

	private:
		const float multiplier;
		// Activity lifetime is owned by the hook layer and outlives this timer view.
		// Keeping one authoritative registry prevents travel and timer hooks from
		// disagreeing about a reused CitySideMissions controller.
		const side_mission::ActivityState& activityState;
	};
}
