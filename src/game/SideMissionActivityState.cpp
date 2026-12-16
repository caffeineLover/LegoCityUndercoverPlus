#include "SideMissionActivityState.h"

#include <cstring>

namespace
{
	constexpr char FreeRunMissionSuffix[] = "_Parkour";

	bool IsFreeRunMissionName(const char* missionName)
	{
		if (missionName == nullptr)
		{
			return false;
		}

		const std::size_t nameLength = std::strlen(missionName);
		constexpr std::size_t suffixLength = sizeof(FreeRunMissionSuffix) - 1;
		return nameLength >= suffixLength &&
			std::memcmp(missionName + nameLength - suffixLength,
				FreeRunMissionSuffix, suffixLength) == 0;
	}
}

side_mission::ActivityState::ActivityState()
{
	Clear();
}

bool side_mission::ActivityState::SetCurrent(
	std::uintptr_t controller, const char* missionName)
{
	if (controller == 0)
	{
		return false;
	}

	const bool isFreeRun = IsFreeRunMissionName(missionName);
	for (auto& slot : slots)
	{
		if (slot.controller.load(std::memory_order_acquire) == controller)
		{
			// CitySideMissions objects are reused between activities. Updating the
			// classification prevents a completed Free Run from scaling a later timer.
			slot.freeRun.store(isFreeRun, std::memory_order_release);
			return true;
		}
	}

	for (auto& slot : slots)
	{
		std::uintptr_t empty = 0;
		if (slot.controller.compare_exchange_strong(empty, controller,
			std::memory_order_acq_rel, std::memory_order_acquire))
		{
			// Native SetCurrent callbacks and subsequent HUD actions run serially on
			// the game thread. Atomic publication also makes read-only diagnostics safe;
			// no HUD action can observe this slot before SetCurrent returns.
			slot.freeRun.store(isFreeRun, std::memory_order_release);
			return true;
		}
		if (empty == controller)
		{
			// Another publication of the same callback is equivalent to the reuse
			// path above and must refresh its classification as well.
			slot.freeRun.store(isFreeRun, std::memory_order_release);
			return true;
		}
	}

	// Four simultaneous controllers exceed the observed two-player lifecycle.
	// We cannot remember an untracked pointer, so keep travel disabled until the
	// owning hooks are torn down instead of guessing when the unknown activity ends.
	overflowed.store(true, std::memory_order_release);
	return false;
}

bool side_mission::ActivityState::ClearCurrent(std::uintptr_t controller)
{
	if (controller == 0)
	{
		return false;
	}

	bool changed = false;
	for (auto& slot : slots)
	{
		std::uintptr_t expected = controller;
		if (slot.controller.compare_exchange_strong(expected, 0,
			std::memory_order_acq_rel, std::memory_order_acquire))
		{
			// Clear every match to self-heal duplicate publication if a future native
			// lifecycle violates the single-game-thread callback invariant.
			slot.freeRun.store(false, std::memory_order_release);
			changed = true;
		}
	}
	return changed;
}

bool side_mission::ActivityState::IsAnyActive() const
{
	if (overflowed.load(std::memory_order_acquire))
	{
		return true;
	}

	for (const auto& slot : slots)
	{
		if (slot.controller.load(std::memory_order_acquire) != 0)
		{
			return true;
		}
	}
	return false;
}

bool side_mission::ActivityState::IsFreeRunActive() const
{
	for (const auto& slot : slots)
	{
		if (slot.controller.load(std::memory_order_acquire) != 0 &&
			slot.freeRun.load(std::memory_order_acquire))
		{
			return true;
		}
	}
	// Overflow is deliberately ignored here. Scaling an unknown challenge timer
	// is more disruptive than leaving an unsupported fifth Free Run unmodified.
	return false;
}

void side_mission::ActivityState::Clear()
{
	for (auto& slot : slots)
	{
		// Remove visibility before clearing classification, so a concurrent reader
		// cannot associate a stale Free Run flag with an active controller.
		slot.controller.store(0, std::memory_order_release);
		slot.freeRun.store(false, std::memory_order_release);
	}
	overflowed.store(false, std::memory_order_release);
}
