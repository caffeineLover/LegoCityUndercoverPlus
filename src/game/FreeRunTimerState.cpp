#include "FreeRunTimerState.h"

free_run::TimerState::TimerState(float configuredMultiplier,
	const side_mission::ActivityState& sharedActivityState) :
	multiplier(configuredMultiplier),
	activityState(sharedActivityState)
{
}

bool free_run::TimerState::IsActive() const
{
	return activityState.IsFreeRunActive();
}

bool free_run::TimerState::IsUnlimited() const
{
	return multiplier == 0.0f && IsActive();
}

float free_run::TimerState::ScaleDuration(float seconds) const
{
	// Unlimited mode deliberately retains a positive internal countdown. Its
	// elapsed value is masked and its UI hidden, avoiding the native zero-duration
	// edge case while preserving the script's collection and completion flow.
	if (!IsActive() || multiplier == 0.0f || multiplier == 1.0f)
	{
		return seconds;
	}
	return seconds * multiplier;
}

float free_run::TimerState::ScaleElapsed(float seconds) const
{
	if (!IsActive() || multiplier == 1.0f)
	{
		return seconds;
	}
	if (multiplier == 0.0f)
	{
		// The Free Run script owns failure and checks elapsed >= logical limit.
		// Returning zero suppresses only that branch; it does not complete the course.
		return 0.0f;
	}
	return seconds / multiplier;
}

bool free_run::TimerState::ShouldShowTimer(bool requestedVisibility) const
{
	return requestedVisibility && !IsUnlimited();
}

bool free_run::TimerState::ShouldEnableLoudTick(bool requestedEnabled) const
{
	return requestedEnabled && !IsUnlimited();
}
