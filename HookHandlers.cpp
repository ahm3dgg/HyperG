#include "HookHandlers.hpp"
#include "EptHooks.hpp"
#include "ntos.hpp"
#include "Logger.hpp"
#include "Utils.hpp"

NTSTATUS 
Hooks::HZwQueryInformationProcess(
	HANDLE ProcessHandle, 
	PROCESSINFOCLASS ProcessInformationClass, 
	PVOID ProcessInformation, 
	ULONG ProcessInformationLength, 
	PULONG ReturnLength)
{
	auto ept_hook_entry = EptGetHookEntryByAddress(Ntos::GetSystemRoutine(L"ZwQueryInformationProcess"));
	auto original = reinterpret_cast<decltype(&ZwQueryInformationProcess)>(ept_hook_entry->Original);
	auto status = original(ProcessHandle, ProcessInformationClass, ProcessInformation, ProcessInformationLength, ReturnLength);

	Logger::Log("ZwQueryInformationProcess(%llx, %llx, %p, %lx, %p)\n", ProcessHandle, ProcessInformationClass, ProcessInformation, ProcessInformationLength, ReturnLength);

	return status;
}