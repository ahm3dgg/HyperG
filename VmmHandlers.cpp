#include "VmmHandlers.hpp"
#include "Ept.hpp"
#include "AsmRoutines.hpp"
#include "Logger.hpp"
#include <ntddk.h>
#include <intrin.h>

bool VmExitHandler::EptViolation(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	UNREFERENCED_PARAMETER(GuestContext);

	GUEST_PHYSICAL_ADDRESS fault_pa{ AsmVmRead(VmcsField::GuestPhysicalAddress) };

	EptBuild(Vcpu, reinterpret_cast<PEPT_COMMON_ENTRY>(Vcpu->pml4), 4, fault_pa.Value);

	INV_EPT_DESCRIPTOR invept_desc = {};
	AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);

	return true;
}

bool VmExitHandler::Cpuid(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	UNREFERENCED_PARAMETER(Vcpu);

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
	
	return true;
}

bool VmExitHandler::Vmcall(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	auto vm_exit_instr = AsmVmRead(VmcsField::GuestRip);
	auto vm_exit_instr_len = AsmVmRead(VmcsField::VmExitInstructionLen);

	auto hypercall_number = static_cast<HypercallNumber>(GuestContext->GpRegisters->Rcx);

	if (hypercall_number == HypercallNumber::StopVmm)
	{
		auto gdt_base = AsmVmRead(VmcsField::GuestGdtrBase);
		auto gdt_limit = AsmVmRead(VmcsField::GuestGdtrLimit);

		auto idt_base = AsmVmRead(VmcsField::GuestIdtrBase);
		auto idt_limit = AsmVmRead(VmcsField::GuestIdtrLimit);

		DESCRIPTOR_TABLE_REGISTER gdtr{ static_cast<u16>(gdt_limit), gdt_base };
		DESCRIPTOR_TABLE_REGISTER idtr{ static_cast<u16>(idt_limit), idt_base };

		AsmWriteGDTR(&gdtr);
		AsmWriteIDTR(&idtr);

		GuestContext->Rflags.CF = 0;
		GuestContext->Rflags.PF = 0;
		GuestContext->Rflags.AF = 0;
		GuestContext->Rflags.ZF = 0;
		GuestContext->Rflags.SF = 0;
		GuestContext->Rflags.OF = 0;
		GuestContext->Rflags.CF = 0;

		GuestContext->GpRegisters->Rax = GuestContext->Rflags.Value;
		GuestContext->GpRegisters->Rcx = vm_exit_instr + vm_exit_instr_len;
		GuestContext->GpRegisters->Rdx = AsmVmRead(VmcsField::GuestRsp);

		EptFree(reinterpret_cast<PEPT_COMMON_ENTRY>(Vcpu->pml4), 4);

		ExFreePool(Vcpu);
		
		return false;
	}

	else
	{
		Logger::LogAndPause("Unrecognized Hypercall\n");
	}

	return true;
}

bool VmExitHandler::ExceptionOrNmi(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	UNREFERENCED_PARAMETER(Vcpu);
	UNREFERENCED_PARAMETER(GuestContext);

	VM_EXIT_INTERRUPT_INFO interrupt_info = { static_cast<u32>(AsmVmRead(VmcsField::VmExitIntrInfo)) };
	auto interrupt_type = static_cast<InterruptType>(interrupt_info.InterruptType);

	if (interrupt_type == InterruptType::SoftwareException)
	{
		auto vector = static_cast<InterruptVector>(interrupt_info.Vector);

		if (vector == InterruptVector::BreakpointException)
		{

		}
	}

	return true;
}

bool VmExitHandler::XSETBV(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	UNREFERENCED_PARAMETER(Vcpu);

	AsmXsetbv(
		static_cast<unsigned long>(GuestContext->GpRegisters->Rcx),
		GuestContext->GpRegisters->Rdx << 32 | GuestContext->GpRegisters->Rax
	);

	return true;
}

bool VmExitHandler::INVD(PVCPU Vcpu, PGUEST_CONTEXT GuestContext)
{
	UNREFERENCED_PARAMETER(Vcpu);
	UNREFERENCED_PARAMETER(GuestContext);

	AsmWbinvd();
	return true;
}
