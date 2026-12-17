#include <windows.h>

#include <MinHook.h>

#include "../game/ExtendedFastTravelHooks.h"

#include <cstdio>

int wmain(int argc, wchar_t** argv)
{
	if (argc != 2)
	{
		return 1;
	}

	// Map the supported executable as an inert image. DONT_RESOLVE_DLL_REFERENCES
	// prevents game initialization while retaining the exact instructions MinHook
	// must decode at both detour RVAs. Localization lookup is intentionally deferred
	// until a live map callback because its registry is runtime-initialized.
	const HMODULE image = LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES);
	if (image == nullptr || MH_Initialize() != MH_OK)
	{
		std::fputs("Cannot initialize the native Extended Fast Travel fixture.\n", stderr);
		if (image != nullptr)
		{
			FreeLibrary(image);
		}
		return 2;
	}

	lcu_fast_travel::Options options;
	options.enabled = true;
	const auto moduleBase = reinterpret_cast<std::uintptr_t>(image);
	MH_STATUS status = lcu_fast_travel::PrepareHooks(moduleBase, options);
	if (status == MH_OK)
	{
		status = lcu_fast_travel::EnableHooks();
	}

	// Production removes detours before clearing original entry points. Repeating
	// that order here catches hook targets that MinHook cannot safely decode while
	// ensuring no trampoline survives after the inert image is unloaded.
	const MH_STATUS cleanup = MH_Uninitialize();
	lcu_fast_travel::ReleaseHooks();
	FreeLibrary(image);
	if (status != MH_OK || cleanup != MH_OK)
	{
		std::fprintf(stderr, "Native Extended Fast Travel hooks failed: setup=%s cleanup=%s\n",
			MH_StatusToString(status), MH_StatusToString(cleanup));
		return 3;
	}

	std::puts("ExtendedFastTravelNativeTests passed");
	return 0;
}
