#include <windows.h>

#include <MinHook.h>

#include "../game/ExtendedFastTravelHooks.h"

#include <cstdio>
#include <cstring>

namespace
{
	constexpr std::uintptr_t UpdateWorldSystemsRva = 0x8E89E0;
	constexpr unsigned char UpdateWorldSystemsEntry[] =
	{
		0x48, 0x8B, 0xC4, 0x53, 0x57, 0x41, 0x54, 0x48,
		0x83, 0xEC, 0x50, 0x48, 0x89, 0x70, 0x18, 0x4C
	};

}

int wmain(int argc, wchar_t** argv)
{
	if (argc != 2)
	{
		return 1;
	}

	// Map the supported executable as an inert image. DONT_RESOLVE_DLL_REFERENCES
	// prevents game initialization while retaining the exact instructions MinHook
	// must decode at all seven current production detours and the candidate world
	// update detour. Localization lookup is intentionally deferred until a live map
	// callback because its registry is runtime-initialized.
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
	MH_STATUS status = std::memcmp(
		reinterpret_cast<const void*>(moduleBase + UpdateWorldSystemsRva),
		UpdateWorldSystemsEntry, sizeof(UpdateWorldSystemsEntry)) == 0 ?
		MH_OK : MH_ERROR_UNSUPPORTED_FUNCTION;
	if (status != MH_OK)
	{
		std::fputs("The world-update entry does not match the supported executable.\n",
			stderr);
	}
	if (status == MH_OK)
	{
		status = lcu_fast_travel::PrepareHooks(moduleBase, options);
	}
	if (status == MH_OK)
	{
		status = lcu_fast_travel::EnableHooks();
	}
	if (status == MH_OK && std::memcmp(
		reinterpret_cast<const void*>(moduleBase + UpdateWorldSystemsRva),
		UpdateWorldSystemsEntry, sizeof(UpdateWorldSystemsEntry)) == 0)
	{
		// This assertion catches an accidental regression where the transition
		// controller is tested as a candidate but omitted from the production hook
		// transaction. The enabled entry must contain MinHook's jump patch.
		std::fputs("The production world-update hook was not enabled.\n", stderr);
		status = MH_ERROR_NOT_EXECUTABLE;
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
