#include "../game/SideMissionActivityState.h"

#include <cstdint>
#include <iostream>

namespace
{
	int failures = 0;

	void Check(bool condition, const char* message)
	{
		if (!condition)
		{
			std::cerr << "FAIL: " << message << '\n';
			++failures;
		}
	}
}

int main()
{
	using side_mission::ActivityState;

	constexpr std::uintptr_t PlayerOne = 0x1000;
	constexpr std::uintptr_t PlayerTwo = 0x2000;
	ActivityState state;
	Check(!state.IsAnyActive() && !state.IsFreeRunActive(),
		"activity tracking starts empty");
	Check(!state.SetCurrent(0, "NY_DT_1924_Parkour"),
		"a null native controller is not publishable state");
	Check(state.SetCurrent(PlayerOne, nullptr),
		"a controller with a missing mission name still blocks unsafe travel");
	Check(state.IsAnyActive() && !state.IsFreeRunActive(),
		"an unknown mission classification fails closed only for travel");
	Check(state.SetCurrent(PlayerOne, "NY_DT_1924_Parkour"),
		"reusing a controller updates its mission classification");
	Check(state.IsFreeRunActive(),
		"the complete Parkour suffix classifies a Free Run");
	Check(state.SetCurrent(PlayerOne, "NY_DT_1924_Parkour"),
		"a duplicate native callback is idempotent");
	Check(state.SetCurrent(PlayerTwo, "NY_CT_1717_TimeTrial"),
		"a second player mission is tracked independently");
	Check(state.IsFreeRunActive(),
		"a non-Free-Run mission does not hide another player's Free Run");
	Check(state.ClearCurrent(PlayerOne),
		"clearing player one removes only that controller");
	Check(state.IsAnyActive() && !state.IsFreeRunActive(),
		"the remaining time trial blocks travel without changing Free Run timing");
	Check(!state.ClearCurrent(PlayerOne),
		"duplicate teardown reports that no state changed");
	Check(state.ClearCurrent(PlayerTwo) && !state.IsAnyActive(),
		"two-player teardown returns the registry to empty");

	Check(state.SetCurrent(0x3000, "A_Mission"),
		"the first transition-overlap slot is available");
	Check(state.SetCurrent(0x4000, "B_Mission"),
		"the second transition-overlap slot is available");
	Check(state.SetCurrent(0x5000, "C_Mission"),
		"the third transition-overlap slot is available");
	Check(state.SetCurrent(0x6000, "D_Parkour"),
		"four overlapping controllers fit the allocation-free registry");
	Check(state.IsFreeRunActive(),
		"Free Run classification works in the final fixed slot");
	Check(!state.SetCurrent(0x7000, "E_Mission"),
		"a fifth controller reports fixed-capacity overflow");
	Check(state.IsAnyActive(),
		"overflow keeps travel blocked when an active controller was not stored");
	Check(state.ClearCurrent(0x3000),
		"known controllers remain clearable after overflow");
	Check(state.ClearCurrent(0x4000),
		"the second known controller clears after overflow");
	Check(state.ClearCurrent(0x5000),
		"the third known controller clears after overflow");
	Check(state.ClearCurrent(0x6000),
		"the final known controller clears after overflow");
	Check(state.IsAnyActive() && !state.IsFreeRunActive(),
		"unknown overflow remains fail-closed for travel but fail-open for timer scaling");
	state.Clear();
	Check(!state.IsAnyActive() && !state.IsFreeRunActive(),
		"explicit hook teardown recovers from overflow and clears classifications");

	if (failures != 0)
	{
		std::cerr << failures << " test(s) failed\n";
		return 1;
	}

	std::cout << "SideMissionActivityStateTests passed\n";
	return 0;
}
