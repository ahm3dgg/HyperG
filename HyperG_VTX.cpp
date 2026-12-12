#include <ntddk.h>
#include <intrin.h>

#include "HyperG_X86Structs.hpp"
#include "HyperG_x86MSRs.hpp"
#include "HyperG_Vmm.hpp"
#include "HyperG_VTX.hpp"
#include "HyperG_Log.hpp"
#include "HyperG_AsmDecls.hpp"
#include "HyperG_Intrin.hpp"
#include "HyperG_Segmentation.hpp"
#include "HyperG_Utils.hpp"

#pragma warning(disable:4996)

constexpr PHYSICAL_ADDRESS MaxPhysicalAddress = { ~0ULL };
constexpr u64 VmmStackSize = 0x6000;

VOID
InitVCPU(PVCPU Vcpu)
{
	IA32_VMX_BASIC vmx_basic = { ReadMsr(MSR::Ia32VmxBasic)};

	auto vmcs =
		MmAllocateContiguousMemory(vmx_basic.RegionSize, MaxPhysicalAddress);

	if (!vmcs)
	{
		Log("Failed to allocate VMCS.\n");
		return;
	}

	auto vmxon =
		MmAllocateContiguousMemory(vmx_basic.RegionSize, MaxPhysicalAddress);

	if (!vmxon)
	{
		Log("Failed to allocate VMXON Region.\n");
		return;
	}

	RtlSecureZeroMemory(vmcs, vmx_basic.RegionSize);
	RtlSecureZeroMemory(vmxon, vmx_basic.RegionSize);
	
	((PVM_HEADER)vmcs)->Bits.RevisionId = vmx_basic.RevisionId;
	((PVM_HEADER)vmxon)->Bits.RevisionId = vmx_basic.RevisionId;

	Vcpu->Vmcs.Virtual = reinterpret_cast<usize>(vmcs);
	Vcpu->Vmcs.Physical = MmGetPhysicalAddress(vmcs).QuadPart;

	Vcpu->Vmxon.Virtual = reinterpret_cast<usize>(vmxon);
	Vcpu->Vmxon.Physical = MmGetPhysicalAddress(vmxon).QuadPart;

	auto cr0_en_mask = ReadMsr(MSR::Ia32VmxCr0Fixed0);
	auto cr4_en_mask = ReadMsr(MSR::Ia32VmxCr4Fixed0);
	auto cr0_ds_mask = ReadMsr(MSR::Ia32VmxCr0Fixed1);
	auto cr4_ds_mask = ReadMsr(MSR::Ia32VmxCr4Fixed1);

	CR0 cr0 { ReadCr0() };
	CR4 cr4 { ReadCr4() };

	cr0.Value = (cr0.Value | cr0_en_mask) & cr0_ds_mask;
	cr4.Value = (cr4.Value | cr4_en_mask) & cr4_ds_mask;
	cr4.VMXE = 1;

	WriteCr0(cr0.Value);
	WriteCr4(cr4.Value);

	IA32_FEATURE_CONTROL feature_control { ReadMsr(MSR::Ia32FeatureControl) };
		
	if (!feature_control.Lock)
	{
		feature_control.Lock = 1;
		feature_control.VmxOutsideSmx = 1;
		WriteMsr(MSR::Ia32FeatureControl, feature_control.Value);
	}
}

NTSTATUS StartVm(PVOID Context)
{
	auto ok = AsmInitializeVm(VmInit, Context);
	
	if (!ok) 
	{
		return STATUS_UNSUCCESSFUL;
	}

	return STATUS_SUCCESS;
}

NTSTATUS StopVm(PVOID Context)
{
	AsmVmCall(static_cast<u32>(HypercallNumber::TerminateVmm), nullptr);
	return STATUS_SUCCESS;
}

VOID
VmMtrrInitialize(PVCPU VCPU)
{
	VCPU->DefaultMemoryType = ReadMsr(MSR::Ia32MtrrDefType);

	MTRR_CAPABILITIES mtrr_cap = { ReadMsr(MSR::Ia32MtrrCap) };

	for (u64 i = 0; i < mtrr_cap.VarCnt; i++)
	{
		auto msr_base = static_cast<MSR>((u64)MSR::Ia32MtrrPhysBaseN + i * 2);
		auto msr_mask = static_cast<MSR>((u64)MSR::Ia32MtrrPhysMaskN + i * 2);

		MTRR_VARIABLE_BASE mtrr_base { ReadMsr(msr_base) };
		MTRR_VARIABLE_MASK mtrr_mask { ReadMsr(msr_mask) };

		VCPU->MtrrData[i].Type = mtrr_base.Type;
		VCPU->MtrrData[i].Enabled = mtrr_mask.Enabled;

		unsigned long bit = 0;
		_BitScanForward64(&bit, mtrr_mask.PhysMask * PAGE_SIZE);

		if (VCPU->MtrrData[i].Enabled)
		{
			auto physc_min = mtrr_base.PhysBase * PAGE_SIZE;
			auto physc_max = physc_min + (1ULL << bit) - 1;

			VCPU->MtrrData[i].PhysicalAddressMin = physc_min;
			VCPU->MtrrData[i].PhysicalAddressMax = physc_max;
		}
	}
}

u32
VmMtrrGetMemoryType(PVCPU VCPU, u64 PageAddress)
{
	
	u32 memory_type = VCPU->DefaultMemoryType;

	for (u64 i = 0; i < ARRAYSIZE(VCPU->MtrrData); i++)
	{
		if (!VCPU->MtrrData[i].Enabled)
		{
			continue;
		}

		if (
			PageAddress + (2_MB - 1) >= VCPU->MtrrData[i].PhysicalAddressMin &&
			PageAddress <= VCPU->MtrrData[i].PhysicalAddressMax)
		{
			memory_type = VCPU->MtrrData[i].Type;
			break;
		}
	}

	return memory_type;
}

PEPT_COMMON_ENTRY
VmEptConstructTable(PVCPU VCPU, PEPT_COMMON_ENTRY Table, usize TableLevel, u64 PhysicalAddress)
{
	GUEST_PHYSICAL_ADDRESS gpa{ PhysicalAddress };

	switch (TableLevel)
	{
		case 4:
		{
			// PML4 (512 GB)
			auto &pml4e = Table[gpa._4KB.PML4Index];

			if (!pml4e.Value)
			{
				auto pdpt = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));
				RtlSecureZeroMemory(pdpt, PAGE_SIZE);

				pml4e.Read = 1;
				pml4e.Write = 1;
				pml4e.Execute = 1;
				pml4e.PageFrameNumber = UtilVirtualToPhysical(pdpt) >> PAGE_SHIFT;
			}

			auto pdpt = reinterpret_cast<PEPT_COMMON_ENTRY>(UtilPhysicalToVirtual(pml4e.PageFrameNumber << PAGE_SHIFT));
			return VmEptConstructTable(VCPU, pdpt, TableLevel - 1, PhysicalAddress);

		} break;

		case 3:
		{
			// PDPT (1GB)

			auto &pdpte = Table[gpa._4KB.PageDirectoryPointerIndex];

			if (!pdpte.Value)
			{
				auto pd = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));
				RtlSecureZeroMemory(pd, PAGE_SIZE);

				pdpte.Read = 1;
				pdpte.Write = 1;
				pdpte.Execute = 1;
				pdpte.PageFrameNumber = UtilVirtualToPhysical(pd) >> PAGE_SHIFT;
			}

			auto pd = reinterpret_cast<PEPT_COMMON_ENTRY>(UtilPhysicalToVirtual(pdpte.PageFrameNumber << PAGE_SHIFT));
			return VmEptConstructTable(VCPU, pd, TableLevel - 1, PhysicalAddress);

		} break;

		case 2:
		{
			// PD (2MB)
			auto &pde = Table[gpa._4KB.PageDirectoryIndex];
		
			if (!pde.Value)
			{
				auto pt = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));
				RtlSecureZeroMemory(pt, PAGE_SIZE);

				pde.Read = 1;
				pde.Write = 1;
				pde.Execute = 1;
				pde.PageFrameNumber = UtilVirtualToPhysical(pt) >> PAGE_SHIFT;
			}

			auto pt = reinterpret_cast<PEPT_COMMON_ENTRY>(UtilPhysicalToVirtual(pde.PageFrameNumber << PAGE_SHIFT));
			return VmEptConstructTable(VCPU, pt, TableLevel - 1, PhysicalAddress);

		} break;

		case 1:
		{
			// PT (4KB)

			auto& pte = Table[gpa._4KB.PageTableIndex];

			if (!pte.Value)
			{
				pte.Read = 1;
				pte.Write = 1;
				pte.Execute = 1;
				pte.PageFrameNumber = PhysicalAddress >> PAGE_SHIFT;
				pte.MemoryType = VmMtrrGetMemoryType(VCPU, PhysicalAddress);
			}

			return &pte;
		};
		default:
		{
			BREAK();
			return nullptr;
		}
	}
}

VOID
VmEptFree(PEPT_COMMON_ENTRY Table, u64 TableLevel)
{
	for (usize i = 0; i < 512; i++)
	{
		auto entry = Table[i];

		if (entry.PageFrameNumber)
		{
			auto sub_table = reinterpret_cast<PEPT_COMMON_ENTRY>(
				UtilPhysicalToVirtual(entry.PageFrameNumber << PAGE_SHIFT));

			switch (TableLevel)
			{
			case 4:	// Table = PML4, SubTable = PDPT
			case 3: // Table = PDPT, SubTable = PD
			{
				VmEptFree(sub_table, TableLevel - 1);
			} break;

			case 2:	// Table = PD, SubTable = PT
			{
				ExFreePool(sub_table);
			} break;
			}
		}
	}

	ExFreePool(Table);
}

VOID
VmEptInitialize(PVCPU VCPU)
{
	usize physc_memory_ranges_count = 0;

	auto physc_memory_ranges = MmGetPhysicalMemoryRanges();
	
	VCPU->pml4 = reinterpret_cast<PEPT_EPML4E>(ExAllocatePool(NonPagedPool, PAGE_SIZE));
	RtlSecureZeroMemory(VCPU->pml4, PAGE_SIZE);

	for (;;)
	{
		auto physc_memory_range = physc_memory_ranges[physc_memory_ranges_count];
		
		if (!physc_memory_range.BaseAddress.QuadPart && !physc_memory_range.NumberOfBytes.QuadPart)
		{
			break;
		}

		physc_memory_ranges_count++;
		
		auto page_count = static_cast<u64>(physc_memory_range.NumberOfBytes.QuadPart) / PAGE_SIZE;

		for (u64 pagei = 0ULL; pagei < page_count; pagei++)
		{
			auto page_address = physc_memory_range.BaseAddress.QuadPart + pagei * PAGE_SIZE;
			
			auto epte = VmEptConstructTable(
				VCPU,
				reinterpret_cast<PEPT_COMMON_ENTRY>(VCPU->pml4), 
				4, 
				page_address);

			if (!epte)
			{
				Log("Failed to construct EPT structures for %llx\n", page_address);
				BREAK();
			}
		}
	}

	ExFreePool(physc_memory_ranges);
}

PEPT_PTE
VmEptGetEntry(PVCPU VCPU, u64 GuestPhysicalAddress)
{
	return nullptr;
}

VOID 
VmInit(usize GuestRip, usize GuestRsp)
{
	PVCPU vcpu = reinterpret_cast<PVCPU>(ExAllocatePool(NonPagedPool, sizeof(VCPU)));

	if (!vcpu)
	{
		Log("Failed to allocate VCPU, short on non-paged pool memory.\n");
		return;
	}
	
	RtlSecureZeroMemory(vcpu, sizeof(VCPU));

	VmMtrrInitialize(vcpu);

	VmEptInitialize(vcpu);

	InitVCPU(vcpu);

	if (VmxOn(vcpu->Vmxon.Physical) != 0)
	{
		Log("VMXON Failed.\n");
		return;
	}

	if (VmClear(vcpu->Vmcs.Physical) != 0)
	{
		Log("VMCLEAR Failed.\n");
		return;
	}

	if (VmPtrld(vcpu->Vmcs.Physical) != 0)
	{
		Log("VMPTRLD Failed.\n");
		return;
	}

	Log("Entered VMX Operation.\n");


	// EPT
	{
		EPT_EPTP ept_ptr = {};
		ept_ptr.PageWalkLength = 3;
		ept_ptr.Type = vcpu->DefaultMemoryType;
		ept_ptr.PageFrameNumber = UtilVirtualToPhysical(vcpu->pml4) >> PAGE_SHIFT;
		
		VmWrite(VmcsField::EptPointer, ept_ptr.Value);
		VmWrite(VmcsField::VirtualProcessorId, 1);
	}

	auto cs = GetSegmentDescriptor(AsmReadCS());
	auto ss = GetSegmentDescriptor(AsmReadSS());
	auto ds = GetSegmentDescriptor(AsmReadDS());
	auto es = GetSegmentDescriptor(AsmReadES());
	auto fs = GetSegmentDescriptor(AsmReadFS());
	auto gs = GetSegmentDescriptor(AsmReadGS());
	auto tr = GetSegmentDescriptor(AsmReadTR());
	auto ldt = GetSegmentDescriptor(AsmReadLDTR());

	auto gdtr = GetGdtr();

	DESCRIPTOR_TABLE_REGISTER idtr = {};
	__sidt(&idtr);

	/// Guest-state Area
	{
		VmWrite(VmcsField::GuestCr0, ReadCr0());
		VmWrite(VmcsField::GuestCr3, ReadCr3());
		VmWrite(VmcsField::GuestCr4, ReadCr4());

		VmWrite(VmcsField::GuestDr7, __readdr(7));

		VmWrite(VmcsField::GuestRsp, GuestRsp);
		VmWrite(VmcsField::GuestRip, GuestRip);
		VmWrite(VmcsField::GuestRflags, ReadRflags());

		VmWrite(VmcsField::GuestCsSelector, cs.Selector);
		VmWrite(VmcsField::GuestCsBase, cs.BaseAddress);
		VmWrite(VmcsField::GuestCsLimit, cs.Limit);
		VmWrite(VmcsField::GuestCsArBytes, cs.AccessRights.Value);

		VmWrite(VmcsField::GuestSsSelector, ss.Selector);
		VmWrite(VmcsField::GuestSsBase, ss.BaseAddress);
		VmWrite(VmcsField::GuestSsLimit, ss.Limit);
		VmWrite(VmcsField::GuestSsArBytes, ss.AccessRights.Value);

		VmWrite(VmcsField::GuestDsSelector, ds.Selector);
		VmWrite(VmcsField::GuestDsBase, ds.BaseAddress);
		VmWrite(VmcsField::GuestDsLimit, ds.Limit);
		VmWrite(VmcsField::GuestDsArBytes, ds.AccessRights.Value);

		VmWrite(VmcsField::GuestEsSelector, es.Selector);
		VmWrite(VmcsField::GuestEsBase, es.BaseAddress);
		VmWrite(VmcsField::GuestEsLimit, es.Limit);
		VmWrite(VmcsField::GuestEsArBytes, es.AccessRights.Value);

		VmWrite(VmcsField::GuestFsSelector, fs.Selector);
		VmWrite(VmcsField::GuestFsBase, ReadMsr(MSR::Ia32FsBase));
		VmWrite(VmcsField::GuestFsLimit, fs.Limit);
		VmWrite(VmcsField::GuestFsArBytes, fs.AccessRights.Value);

		VmWrite(VmcsField::GuestGsSelector, gs.Selector);
		VmWrite(VmcsField::GuestGsBase, ReadMsr(MSR::Ia32GsBase));
		VmWrite(VmcsField::GuestGsLimit, gs.Limit);
		VmWrite(VmcsField::GuestGsArBytes, gs.AccessRights.Value);

		VmWrite(VmcsField::GuestLdtrSelector, ldt.Selector);
		VmWrite(VmcsField::GuestLdtrBase, ldt.BaseAddress);
		VmWrite(VmcsField::GuestLdtrLimit, ldt.Limit);
		VmWrite(VmcsField::GuestLdtrArBytes, ldt.AccessRights.Value);

		VmWrite(VmcsField::GuestTrSelector, tr.Selector);
		VmWrite(VmcsField::GuestTrBase, tr.BaseAddress);
		VmWrite(VmcsField::GuestTrLimit, tr.Limit);
		VmWrite(VmcsField::GuestTrArBytes, tr.AccessRights.Value);

		VmWrite(VmcsField::GuestGdtrBase, gdtr.Base);
		VmWrite(VmcsField::GuestGdtrLimit, gdtr.Limit);
		VmWrite(VmcsField::GuestIdtrBase, idtr.Base);
		VmWrite(VmcsField::GuestIdtrLimit, idtr.Limit);

		VmWrite(VmcsField::GuestIa32Debugctl, ReadMsr(MSR::Ia32Debugctl));
		VmWrite(VmcsField::GuestSysenterCs, ReadMsr(MSR::Ia32SysenterCs));
		VmWrite(VmcsField::GuestSysenterEsp, ReadMsr(MSR::Ia32SysenterEsp));
		VmWrite(VmcsField::GuestSysenterEip, ReadMsr(MSR::Ia32SysenterEip));
		VmWrite(VmcsField::VmcsLinkPointer, ~0ULL);
	}

	// Host-state Area
	{
		VmWrite(VmcsField::HostCr0, ReadCr0());
		VmWrite(VmcsField::HostCr3, ReadCr3());
		VmWrite(VmcsField::HostCr4, ReadCr4());

		auto vmm_stack = MmAllocateContiguousMemory(VmmStackSize, MaxPhysicalAddress);
		auto vmm_stack_base = reinterpret_cast<usize>(vmm_stack) + VmmStackSize;
		RtlSecureZeroMemory(vmm_stack, VmmStackSize);
		
		auto pvcpu =
			reinterpret_cast<PVCPU*>(
				reinterpret_cast<usize>(vmm_stack_base) - sizeof(usize)
				);

		*pvcpu = vcpu;

		auto vmm_rsp_initial = ALIGN_DOWN_BY(vmm_stack_base - sizeof(usize), 16);

		Log("HostRsp -> %llx\n", vmm_rsp_initial);
		Log("VCPU Pointer -> %llx\n", pvcpu);

		VmWrite(VmcsField::HostRsp, vmm_rsp_initial);
		VmWrite(VmcsField::HostRip, (usize)AsmVmmEntryPoint);

		VmWrite(VmcsField::HostCsSelector, cs.Selector & 0xF8);
		VmWrite(VmcsField::HostSsSelector, ss.Selector & 0xF8);
		VmWrite(VmcsField::HostDsSelector, ds.Selector & 0xF8);
		VmWrite(VmcsField::HostEsSelector, es.Selector & 0xF8);
		VmWrite(VmcsField::HostFsSelector, fs.Selector & 0xF8);
		VmWrite(VmcsField::HostGsSelector, gs.Selector & 0xF8);
		VmWrite(VmcsField::HostTrSelector, tr.Selector & 0xF8);

		VmWrite(VmcsField::HostFsBase, ReadMsr(MSR::Ia32FsBase));
		VmWrite(VmcsField::HostGsBase, ReadMsr(MSR::Ia32GsBase));
		VmWrite(VmcsField::HostTrBase, tr.BaseAddress);
		VmWrite(VmcsField::HostGdtrBase, gdtr.Base);
		VmWrite(VmcsField::HostIdtrBase, idtr.Base);

		VmWrite(VmcsField::HostIa32SysenterCs, ReadMsr(MSR::Ia32SysenterCs));
		VmWrite(VmcsField::HostIa32SysenterEsp, ReadMsr(MSR::Ia32SysenterEsp));
		VmWrite(VmcsField::HostIa32SysenterEip, ReadMsr(MSR::Ia32SysenterEip));
	}

	// VMX Controls
	{
		auto AdjustControls = [](MSR Msr, u32 Value) -> u32 {
			auto msr_value = ReadMsr(Msr);
			Value &= (msr_value >> 32);
			Value |= (msr_value & 0xff'ff'ff'ff);
			return Value;
		};

		VMX_PRIMARY_CONTROLS vmx_primary_controls = {};
		vmx_primary_controls.UseMsrBitmaps = true;
		vmx_primary_controls.ActivateSecondaryControls = true;
		VmWrite(VmcsField::CpuBasedVmExecControl,
			AdjustControls(MSR::Ia32VmxTrueProcBasedCtls, vmx_primary_controls.Value));

		VMX_SECONDARY_CONTROLS vmx_secondary_controls = {};
		vmx_secondary_controls.EnableXSAVES = true;
		vmx_secondary_controls.EnableInvpcid = true;
		vmx_secondary_controls.EnableRdtscp = true;
		vmx_secondary_controls.EnableVpid = true;
		vmx_secondary_controls.EnableEpt = true;
		VmWrite(VmcsField::SecondaryVmExecControl,
			AdjustControls(MSR::Ia32VmxProcBasedCtls2, vmx_secondary_controls.Value));

		VMX_PIN_CONTROLS vmx_pin_controls = {};
		VmWrite(VmcsField::PinBasedVmExecControl,
			AdjustControls(MSR::Ia32VmxTruePinbasedCtls, vmx_pin_controls.Value));

		VMX_ENTRY_CONTROLS vmx_entry_controls = {};
		vmx_entry_controls.Ia32eModeGuest = true;
		VmWrite(VmcsField::VmEntryControls,
			AdjustControls(MSR::Ia32VmxTrueEntryCtls, vmx_entry_controls.Value));

		VMX_EXIT_CONTROLS vmx_exit_controls = {};
		vmx_exit_controls.HostAddressSpaceSize = true;
		VmWrite(VmcsField::VmExitControls,
			AdjustControls(MSR::Ia32VmxTrueExitCtls, vmx_exit_controls.Value));
	}

	auto msr_bitmap = MmAllocateContiguousMemory(PAGE_SIZE, MaxPhysicalAddress);
	auto msr_bitmap_physc = MmGetPhysicalAddress(msr_bitmap).QuadPart;
	RtlSecureZeroMemory(msr_bitmap, PAGE_SIZE);
	VmWrite(VmcsField::MsrBitmap, msr_bitmap_physc);

	VmLaunch();
}

bool VmExitHandler(PVOID InitialRsp)
{
	auto vm_exit_reason = static_cast<VmxExitReason>(VmRead(VmcsField::VmExitReason));
	auto vm_exit_instr = VmRead(VmcsField::GuestRip);
	auto vm_exit_instr_len = VmRead(VmcsField::VmExitInstructionLen);

	GUEST_CONTEXT guest_context = {
		reinterpret_cast<PGUEST_GP_REGISTER_CONTEXT>(InitialRsp),
		{ VmRead(VmcsField::GuestRflags) },
	};

	auto vmm_stack_base = reinterpret_cast<usize>(InitialRsp) + sizeof(GUEST_GP_REGISTER_CONTEXT);
	auto vcpu = *reinterpret_cast<PVCPU*>(vmm_stack_base + 8);

	switch (vm_exit_reason)
	{
		case VmxExitReason::Cpuid:
		{
			s32 cpu_info[4];
			__cpuidex(cpu_info, guest_context.GpRegisters->Rax, guest_context.GpRegisters->Rcx);
			guest_context.GpRegisters->Rax = cpu_info[0];
			guest_context.GpRegisters->Rbx = cpu_info[1];
			guest_context.GpRegisters->Rcx = cpu_info[2];
			guest_context.GpRegisters->Rdx = cpu_info[3];
		} break;

		case VmxExitReason::Invd:
		{
			__wbinvd();
		} break;

		case VmxExitReason::Xsetbv:
		{
			_xsetbv(
				guest_context.GpRegisters->Rcx,
				guest_context.GpRegisters->Rdx << 32 | guest_context.GpRegisters->Rax
			);
		} break;

		case VmxExitReason::Vmcall:
		{
			auto hypercall_number = static_cast<HypercallNumber>(guest_context.GpRegisters->Rcx);
			
			switch (hypercall_number)
			{
				case HypercallNumber::TerminateVmm:
				{
					auto gdt_base = VmRead(VmcsField::GuestGdtrBase);
					auto gdt_limit = VmRead(VmcsField::GuestGdtrLimit);

					auto idt_base = VmRead(VmcsField::GuestIdtrBase);
					auto idt_limit = VmRead(VmcsField::GuestIdtrLimit);

					DESCRIPTOR_TABLE_REGISTER gdtr { gdt_limit, gdt_base };
					DESCRIPTOR_TABLE_REGISTER idtr { idt_limit, idt_base };

					AsmWriteGDTR(&gdtr);
					AsmWriteIDTR(&idtr);

					guest_context.Rflags.CF = 0;
					guest_context.Rflags.PF = 0;
					guest_context.Rflags.AF = 0;
					guest_context.Rflags.ZF = 0;
					guest_context.Rflags.SF = 0;
					guest_context.Rflags.OF = 0;
					guest_context.Rflags.CF = 0;

					guest_context.GpRegisters->Rax = guest_context.Rflags.Value;
					guest_context.GpRegisters->Rcx = vm_exit_instr + vm_exit_instr_len;
					guest_context.GpRegisters->Rdx = VmRead(VmcsField::GuestRsp);

					VmEptFree(reinterpret_cast<PEPT_COMMON_ENTRY>(vcpu->pml4), 4);

					ExFreePool(vcpu);

					return false;

				} break;
			}

		} break;

		case VmxExitReason::EptViolation:
		{
			auto fault_pa = VmRead(VmcsField::GuestPhysicalAddress);
			VmEptConstructTable(vcpu, reinterpret_cast<PEPT_COMMON_ENTRY>(vcpu->pml4), 4, fault_pa);

			INV_EPT_DESCRIPTOR invept_desc = {};
			AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);

			return true;
		}

		default:
		{
			Log("Unhandled VM Exit.");
			BREAK();
		};
	}

	VmWrite(VmcsField::GuestRip, vm_exit_instr + vm_exit_instr_len);

	return true;
}