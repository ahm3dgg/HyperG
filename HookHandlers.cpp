#include "HookHandlers.hpp"
#include "EptHooks.hpp"
#include "ntos.hpp"
#include "Logger.hpp"
#include "Utils.hpp"

NTSTATUS
Hooks::ZwQueryInformationProcess(
	HANDLE ProcessHandle,
	PROCESSINFOCLASS ProcessInformationClass,
	PVOID ProcessInformation,
	ULONG ProcessInformationLength,
	PULONG ReturnLength)
{
	Logger::Log("ZwQueryInformationProcess(%llx, %llx, %p, %lx, %p)\n",
		ProcessHandle,
		ProcessInformationClass,
		ProcessInformation,
		ProcessInformationLength,
		ReturnLength
	);

	return STATUS_SUCCESS;
}

VOID Hooks::ExFreePoolWithTag(PVOID P, ULONG Tag)
{
	Logger::Log("Freeing %p | Tag: %c%c%c%c\n", P, Tag & 0xff, (Tag >> 8) & 0xff, (Tag >> 16) & 0xff, (Tag >> 24) & 0xff);
}