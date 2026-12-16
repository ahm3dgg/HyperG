#include <ntddk.h>

#include "Utils.hpp"
#include "Vmm.hpp"
#include "Logger.hpp"
#include "AsmRoutines.hpp"

VOID
DriverUnload(PDRIVER_OBJECT DriverObject)
{
	UNREFERENCED_PARAMETER(DriverObject);
	Logger::Log("HyperG Unloaded.\n");
	Parallel::Distribute(VmStop, nullptr);
}

NTSTATUS 
DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(DriverObject);
	UNREFERENCED_PARAMETER(RegistryPath);

	DriverObject->DriverUnload = DriverUnload;

	Logger::Log("HyperG Loaded.\n");

	Parallel::Distribute(VmStart, nullptr);

	return STATUS_SUCCESS;
}