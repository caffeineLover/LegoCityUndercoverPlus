#pragma once

#include <cstdint>

#include <MinHook.h>

#include "ExtendedFastTravelState.h"

namespace lcu_fast_travel
{
	// Hook creation and enablement remain separate so these detours participate in
	// the DLL's all-or-nothing MinHook startup transaction.
	MH_STATUS PrepareHooks(std::uintptr_t moduleBase, const Options& options);
	MH_STATUS EnableHooks();

	// Release is called only after MinHook has removed the detours. It is therefore
	// safe to discard original entry points without racing an in-flight callback.
	void ReleaseHooks() noexcept;
}
