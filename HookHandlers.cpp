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