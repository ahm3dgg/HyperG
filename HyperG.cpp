#include "ntos.hpp"

#include "Utils.hpp"
#include "Vmm.hpp"
#include "Logger.hpp"
#include "AsmRoutines.hpp"

#include "Ept.hpp"
#include "HookHandlers.hpp"
#include "EptHooks.hpp"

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

	Logger::LogAndPause("HyperG Loaded.\n");

	VmmOverrideVmExitHandler(
		VmExitReason::EptViolation,
		[](PVCPU VCpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip) -> bool
		{
			UNREFERENCED_PARAMETER(GuestContext);

			EPT_EXIT_QUALIFICATION ept_exit_qual{ AsmVmRead(VmcsField::ExitQualification) };
			GUEST_PHYSICAL_ADDRESS fault_pa{ AsmVmRead(VmcsField::GuestPhysicalAddress) };

			if (ept_exit_qual.Readable || ept_exit_qual.Writeable || ept_exit_qual.Executable)
			{
				if (ept_exit_qual.CausedByTranslation)
				{
					bool read_failure = ept_exit_qual.Read && !ept_exit_qual.Readable;
					bool write_failure = ept_exit_qual.Write && !ept_exit_qual.Writeable;

					if (read_failure || write_failure)
					{
						auto hook = EptGetHookEntryByPhysical(fault_pa.Value);

						if (hook)
						{
							auto epte = EptGetPte(VCpu, hook->PagePhysical);

							epte->Read = 1;
							epte->Write = 1;
							epte->PageFrameNumber = hook->PagePhysical >> PAGE_SHIFT;

							VCpu->SteppedHook = hook;
							VmmEnableMTF();
						}
					}
				}
			}

			else
			{
				EptBuild(VCpu, reinterpret_cast<PEPT_COMMON_ENTRY>(VCpu->pml4), 4, fault_pa.Value);
			}

			INV_EPT_DESCRIPTOR invept_desc = {};
			AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);

			*AdvanceRip = false;
			return true;
		}
	);

	VmmOverrideVmExitHandler(
		VmExitReason::MonitorTrapFlag,
		[](PVCPU VCpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip) -> bool
		{
			UNREFERENCED_PARAMETER(GuestContext);

			auto hook = VCpu->SteppedHook;

			if (hook)
			{
				auto epte = EptGetPte(VCpu, hook->PagePhysical);

				epte->Read = 0;
				epte->Write = 0;
				epte->PageFrameNumber = TranslationUtils::VirtualToPhysical(hook->ExecPage) >> PAGE_SHIFT;

				VCpu->SteppedHook = nullptr;

				INV_EPT_DESCRIPTOR invept_desc = {};
				AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);
			}

			VmmDisableMTF();

			*AdvanceRip = false;
			return true;
		}
	);

	VmmOverrideVmExitHandler(
		VmExitReason::ExceptionOrNmi,
		[](PVCPU VCpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip) -> bool
		{
			UNREFERENCED_PARAMETER(VCpu);
			UNREFERENCED_PARAMETER(GuestContext);

			VM_EXIT_INTERRUPT_INFO interrupt_info = { static_cast<u32>(AsmVmRead(VmcsField::VmExitIntrInfo)) };
			auto interrupt_type = static_cast<InterruptType>(interrupt_info.InterruptType);

			if (interrupt_type == InterruptType::SoftwareException)
			{
				auto vector = static_cast<InterruptVector>(interrupt_info.Vector);

				if (vector == InterruptVector::BreakpointException)
				{
					auto ept_hook_entry = EptGetHookEntryByAddress((PVOID)GuestContext->Rip);

					if (ept_hook_entry)
					{
						AsmVmWrite(VmcsField::GuestRip, (usize)ept_hook_entry->Handler);
					}

					else
					{
						AsmVmWrite(VmcsField::VmEntryIntrInfoField, interrupt_info.Value);
						AsmVmWrite(VmcsField::VmEntryInstructionLen, AsmVmRead(VmcsField::VmExitInstructionLen));
					}
				}
			}

			*AdvanceRip = false;
			return true;
		}
	);

	gSystemCr3 = AsmReadCr3();
	
	// This is just provided as an example
	{
		if (!EptNewHook(
			Ntos::GetSystemRoutine(L"ZwQueryInformationProcess"),
			EptHook::PostCall<ZwQueryInformationProcess, Hooks::ZwQueryInformationProcess, L"ZwQueryInformationProcess">()))
		{
			return STATUS_UNSUCCESSFUL;
		}

		if (!EptNewHook(
			Ntos::GetSystemRoutine(L"PsSetCreateProcessNotifyRoutineEx"),
			EptHook::PreCall<PsSetCreateProcessNotifyRoutineEx, Hooks::PsSetCreateProcessNotifyRoutineEx, L"PsSetCreateProcessNotifyRoutineEx">()))
		{
			return STATUS_UNSUCCESSFUL;
		}

		VmmRegisterVmLaunchPreCallback(
			[](PVCPU vcpu) -> void
			{
				AsmVmWrite(VmcsField::ExceptionBitmap,
					static_cast<usize>(InterruptVectorMask::BreakpointException));

				EptApplyHooks(vcpu);
			}
		);
	}

	Parallel::Distribute(VmStart, nullptr);

	return STATUS_SUCCESS;
}