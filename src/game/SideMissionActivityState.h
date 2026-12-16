#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace side_mission
{
	class ActivityState
	{
	public:
		ActivityState();

		// The controller is the stable per-player CitySideMissions `this` pointer.
		// A missing mission name is still recorded as active: unknown classification
		// must block travel, but must not accidentally enable Free Run timer scaling.
		bool SetCurrent(std::uintptr_t controller, const char* missionName);
		bool ClearCurrent(std::uintptr_t controller);
		bool IsAnyActive() const;
		bool IsFreeRunActive() const;

		// Clear is reserved for hook teardown. It also resets capacity overflow,
		// which cannot safely be inferred from later callbacks for untracked entries.
		void Clear();

	private:
		struct Slot
		{
			std::atomic<std::uintptr_t> controller{ 0 };
			std::atomic<bool> freeRun{ false };
		};

		// Two slots cover local co-op. Two more tolerate old and replacement
		// controllers overlapping during native level or player transitions without
		// allocating memory inside a game detour.
		static constexpr std::size_t Capacity = 4;
		std::array<Slot, Capacity> slots;
		std::atomic<bool> overflowed{ false };
	};
}
