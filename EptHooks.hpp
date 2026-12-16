#pragma once

#include <ntddk.h>

typedef struct _HOOKED_FUNCTION_ENTRY
{
	LIST_ENTRY HookedFunctionListEntry;
	PVOID Function;
	PVOID Handler;
	PVOID RWPage;
	PVOID ExecPage;
	PVOID Original;
} HOOKED_FUNCTION_ENTRY, * PHOOKED_FUNCTION_ENTRY;

PHOOKED_FUNCTION_ENTRY
EptNewHook(PVOID Target, PVOID Handler);

PHOOKED_FUNCTION_ENTRY
EptHookGetEntry(PVOID Target);