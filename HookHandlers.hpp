#pragma once
#include <ntddk.h>
#include "EptHooks.hpp"
#include "Utils.hpp"

namespace Hooks
{
	void
	ZwQueryInformationProcess(
		const			 NTSTATUS& NtStatus,
		HANDLE           ProcessHandle,
		PROCESSINFOCLASS ProcessInformationClass,
		PVOID            ProcessInformation,
		ULONG            ProcessInformationLength,
		PULONG           ReturnLength
	);

	void
	PsSetCreateProcessNotifyRoutineEx(
		PCREATE_PROCESS_NOTIFY_ROUTINE_EX& NotifyRoutine,
		BOOLEAN                           Remove
	);
}