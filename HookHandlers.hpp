#pragma once
#include <ntddk.h>

namespace Hooks
{
	NTSTATUS 
	HZwQueryInformationProcess(
		HANDLE           ProcessHandle,
		PROCESSINFOCLASS ProcessInformationClass,
		PVOID            ProcessInformation,
		ULONG            ProcessInformationLength,
		PULONG           ReturnLength
	);
}