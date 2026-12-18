#pragma once

#include "Vmm.hpp"
#include "Ept.hpp"
#include "ThreadGuard.hpp"
#include "NtAtomic.hpp"
#include "HookGen.hpp"
#include "Utils.hpp"

typedef struct _HOOKED_FUNCTION_ENTRY
{
	LIST_ENTRY HookedFunctionListEntry;
	PVOID Function;
	PVOID Handler;
	u64 PagePhysical;
	PVOID ExecPage;
	PVOID Original;
} HOOKED_FUNCTION_ENTRY, * PHOOKED_FUNCTION_ENTRY;

PHOOKED_FUNCTION_ENTRY
EptNewHook(PVOID Target, PVOID Handler);

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByPage(PVOID Target);

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByAddress(PVOID Target);

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByPhysical(u64 PhysicalAddress);

void
EptApplyHooks(PVCPU VCpu);

void*
EptHookGetOriginal(PVOID Target);

struct EptHookEngine
{
	static void* ResolveTarget(const wchar_t* name) noexcept
	{
		return Ntos::GetSystemRoutine(name);
	}

	static void* GetOriginal(void* target) noexcept
	{
		auto* entry = EptGetHookEntryByAddress(target);
		return entry ? reinterpret_cast<void*>(entry->Original) : nullptr;
	}
};

template <typename Engine, typename Guard, typename Atomics>
struct Backend : Engine, Guard, Atomics
{
	using Atomic = Atomics;
};

using EptHook = HookGen::Framework<Backend<EptHookEngine, ThreadGuard, NtAtomic>>;