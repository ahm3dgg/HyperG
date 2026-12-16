#pragma once

#include "Vmm.hpp"
#include "Ept.hpp"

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