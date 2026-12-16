#pragma once

#include <cstdint>

#include <MinHook.h>

namespace lcu_free_run
{
	// Free Run hooks join the DLL's create-then-enable transaction. Keeping those
	// phases separate ensures a partial failure cannot leave only half of the
	// paired HUD transformations active.
	MH_STATUS PrepareHooks(std::uintptr_t moduleBase, float multiplier);
	MH_STATUS EnableHooks();
	// Extended fast travel consumes only this read-only activity signal; ownership
	// of native controller pointers remains inside the already-established hooks.
	bool IsAnySideMissionActive() noexcept;

	// Release is called after MinHook has removed the detours, so clearing original
	// function pointers and tracked native controllers cannot race a callback.
	void ReleaseHooks() noexcept;
}
