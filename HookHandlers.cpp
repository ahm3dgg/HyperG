#include "HookHandlers.hpp"
#include "EptHooks.hpp"
#include "ntos.hpp"
#include "Logger.hpp"
#include "Utils.hpp"

void
Hooks::ZwQueryInformationProcess(
	const NTSTATUS& NtStatus,
	HANDLE ProcessHandle,
	PROCESSINFOCLASS ProcessInformationClass,
	PVOID ProcessInformation,
	ULONG ProcessInformationLength,
	PULONG ReturnLength)
{
	Logger::Log("ZwQueryInformationProcess(%llx, %llx, %p, %lx, %p) = %lx\n",
		ProcessHandle,
		ProcessInformationClass,
		ProcessInformation,
		ProcessInformationLength,
		ReturnLength,
		NtStatus
	);
}

VOID
FakeNotifyRoutine(
	_Inout_ PEPROCESS Process,
	_In_ HANDLE ProcessId,
	_Inout_opt_ PPS_CREATE_NOTIFY_INFO CreateInfo)
{
	if (CreateInfo)
		Logger::Log("Process Created %wZ\n", CreateInfo->ImageFileName);
}

void Hooks::PsSetCreateProcessNotifyRoutineEx(PCREATE_PROCESS_NOTIFY_ROUTINE_EX& NotifyRoutine, BOOLEAN Remove)
{
	if (!Remove)
	{
		NotifyRoutine = FakeNotifyRoutine;
	}
}
