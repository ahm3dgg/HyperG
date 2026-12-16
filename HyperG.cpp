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

	VmmOverrideVmExitHandler(VmxExitReason::Cpuid, 
	[](PVCPU VCpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip) -> bool 
	{
		UNREFERENCED_PARAMETER(VCpu);

		u32 cpu_info[4];

		AsmCpuid(
			cpu_info,
			static_cast<int>(GuestContext->GpRegisters->Rax),
			static_cast<int>(GuestContext->GpRegisters->Rcx)
		);

		GuestContext->GpRegisters->Rax = cpu_info[0];
		GuestContext->GpRegisters->Rbx = cpu_info[1];
		GuestContext->GpRegisters->Rcx = cpu_info[2];
		GuestContext->GpRegisters->Rdx = cpu_info[3];

		*AdvanceRip = true;
		return true;
	});

	Parallel::Distribute(VmStart, nullptr);

	return STATUS_SUCCESS;
}