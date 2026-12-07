#include <ntddk.h>

#include "HyperG_Utils.hpp"
#include "HyperG_VTX.hpp"
#include "HyperG_Segmentation.hpp"
#include "HyperG_AsmDecls.hpp"
#include "HyperG_Log.hpp"
#include "HyperG_X86Structs.hpp"
#include "HyperG_Intrin.hpp"

VOID
DriverUnload(PDRIVER_OBJECT DriverObject)
{
	UNREFERENCED_PARAMETER(DriverObject);
	Log("[+] HyperG Unloaded.\n");
	UtilForEachProcessor(StopVm, nullptr);

	CR4 cr4{ ReadCr4() };
	cr4.VMXE = false;
	WriteCr4(cr4.Value);
}

NTSTATUS 
DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(DriverObject);
	UNREFERENCED_PARAMETER(RegistryPath);

	DriverObject->DriverUnload = DriverUnload;

	Log("[+] HyperG Loaded.\n");
	UtilForEachProcessor(StartVm, nullptr);

	return STATUS_SUCCESS;
}