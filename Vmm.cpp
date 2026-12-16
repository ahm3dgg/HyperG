#include "Vmm.hpp"
#include "Segmentation.hpp"
#include "AsmRoutines.hpp"
#include "IA32.hpp"
#include "Units.hpp"
#include "Logger.hpp"
#include "Utils.hpp"
#include "VmmHandlers.hpp"
#include "Mtrrs.hpp"
#include "Ept.hpp"

constexpr u64 VmExitReasonsCount = 86;

struct VmxExitTable
{
	TVmExitHandler Handlers[VmExitReasonsCount];

	constexpr auto operator[](usize Index) -> TVmExitHandler&
	{
		return Handlers[Index];
	}

	constexpr auto operator[](VmxExitReason VmExitReason) -> TVmExitHandler&
	{
		return Handlers[static_cast<usize>(VmExitReason)];
	}

	constexpr auto operator[](VmxExitReason VmExitReason) const -> const TVmExitHandler&
	{
		return Handlers[static_cast<usize>(VmExitReason)];
	}
};

static constexpr VmxExitTable BuildVmxExitTable()
{
	VmxExitTable VmExitTable{};

	for (usize i = 0; i < VmExitReasonsCount; i++)
	{
		VmExitTable[i] = VmExitHandler::Default;
	}

	VmExitTable[VmxExitReason::Cpuid] = VmExitHandler::Cpuid;
	VmExitTable[VmxExitReason::Xsetbv] = VmExitHandler::XSETBV;
	VmExitTable[VmxExitReason::Wbinvd] = VmExitHandler::WBINVD;
	VmExitTable[VmxExitReason::EptViolation] = VmExitHandler::EptViolation;
	VmExitTable[VmxExitReason::Vmcall] = VmExitHandler::Vmcall;
	VmExitTable[VmxExitReason::ExceptionOrNmi] = VmExitHandler::ExceptionOrNmi;

	return VmExitTable;
}

static constinit VmxExitTable VmxExitHandlers = BuildVmxExitTable();

FORCEINLINE constexpr PHYSICAL_ADDRESS MaxPhysicalAddress() { PHYSICAL_ADDRESS pa = {}; pa.QuadPart = ~0ULL; return pa; };
constexpr u64 VmmStackSize = 0x6000;

static TVmLaunchPreCallback gVmLaunchPreCallback;
u64 gSystemCr3;

static void
VmmEnableVmx(PVCPU Vcpu)
{
	IA32_VMX_BASIC vmx_basic = { AsmReadMsr(Msr::Ia32VmxBasic) };

	auto vmcs =
		MmAllocateContiguousMemory(vmx_basic.RegionSize, MaxPhysicalAddress());

	if (!vmcs)
	{
		Logger::Log("Failed to allocate VMCS.\n");
		return;
	}

	auto vmxon =
		MmAllocateContiguousMemory(vmx_basic.RegionSize, MaxPhysicalAddress());

	if (!vmxon)
	{
		Logger::Log("Failed to allocate VMXON Region.\n");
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

	auto cr0_en_mask = AsmReadMsr(Msr::Ia32VmxCr0Fixed0);
	auto cr4_en_mask = AsmReadMsr(Msr::Ia32VmxCr4Fixed0);
	auto cr0_ds_mask = AsmReadMsr(Msr::Ia32VmxCr0Fixed1);
	auto cr4_ds_mask = AsmReadMsr(Msr::Ia32VmxCr4Fixed1);

	CR0 cr0{ AsmReadCr0() };
	CR4 cr4{ AsmReadCr4() };

	cr0.Value = (cr0.Value | cr0_en_mask) & cr0_ds_mask;
	cr4.Value = (cr4.Value | cr4_en_mask) & cr4_ds_mask;
	cr4.VMXE = 1;

	AsmWriteCr0(cr0.Value);
	AsmWriteCr4(cr4.Value);

	IA32_FEATURE_CONTROL feature_control{ AsmReadMsr(Msr::Ia32FeatureControl) };

	if (!feature_control.Lock)
	{
		feature_control.Lock = 1;
		feature_control.VmxOutsideSmx = 1;
		AsmWriteMsr(Msr::Ia32FeatureControl, feature_control.Value);
	}
}

static void
VmmInitializeVm(usize GuestRip, usize GuestRsp)
{
	PVCPU vcpu = reinterpret_cast<PVCPU>(ExAllocatePool(NonPagedPool, sizeof(VCPU)));

	if (!vcpu)
	{
		Logger::Log("Failed to allocate VCPU, short on non-paged pool memory.\n");
		return;
	}

	RtlSecureZeroMemory(vcpu, sizeof(VCPU));

	MtrrsCollect();

	EptInitialize(vcpu);

	VmmEnableVmx(vcpu);

	if (AsmVmxOn(vcpu->Vmxon.Physical) != 0)
	{
		Logger::Log("VMXON Failed.\n");
		return;
	}

	if (AsmVmClear(vcpu->Vmcs.Physical) != 0)
	{
		Logger::Log("VMCLEAR Failed.\n");
		return;
	}

	if (AsmVmPtrld(vcpu->Vmcs.Physical) != 0)
	{
		Logger::Log("VMPTRLD Failed.\n");
		return;
	}

	Logger::Log("Entered VMX Operation.\n");


	// EPT
	{
		EPT_EPTP ept_ptr = {};
		ept_ptr.PageWalkLength = 3;
		ept_ptr.Type = MtrrDefaultMemoryType();
		ept_ptr.PageFrameNumber = TranslationUtils::VirtualToPhysical(vcpu->pml4) >> PAGE_SHIFT;

		AsmVmWrite(VmcsField::EptPointer, ept_ptr.Value);
		AsmVmWrite(VmcsField::VirtualProcessorId, 1);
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
	AsmReadIDTR(&idtr);

	/// Guest-state Area
	{
		AsmVmWrite(VmcsField::GuestCr0, AsmReadCr0());
		AsmVmWrite(VmcsField::GuestCr3, AsmReadCr3());
		AsmVmWrite(VmcsField::GuestCr4, AsmReadCr4());

		AsmVmWrite(VmcsField::GuestDr7, AsmReadDr(7));

		AsmVmWrite(VmcsField::GuestRsp, GuestRsp);
		AsmVmWrite(VmcsField::GuestRip, GuestRip);
		AsmVmWrite(VmcsField::GuestRflags, AsmReadRflags());

		AsmVmWrite(VmcsField::GuestCsSelector, cs.Selector);
		AsmVmWrite(VmcsField::GuestCsBase, cs.BaseAddress);
		AsmVmWrite(VmcsField::GuestCsLimit, cs.Limit);
		AsmVmWrite(VmcsField::GuestCsArBytes, cs.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestSsSelector, ss.Selector);
		AsmVmWrite(VmcsField::GuestSsBase, ss.BaseAddress);
		AsmVmWrite(VmcsField::GuestSsLimit, ss.Limit);
		AsmVmWrite(VmcsField::GuestSsArBytes, ss.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestDsSelector, ds.Selector);
		AsmVmWrite(VmcsField::GuestDsBase, ds.BaseAddress);
		AsmVmWrite(VmcsField::GuestDsLimit, ds.Limit);
		AsmVmWrite(VmcsField::GuestDsArBytes, ds.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestEsSelector, es.Selector);
		AsmVmWrite(VmcsField::GuestEsBase, es.BaseAddress);
		AsmVmWrite(VmcsField::GuestEsLimit, es.Limit);
		AsmVmWrite(VmcsField::GuestEsArBytes, es.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestFsSelector, fs.Selector);
		AsmVmWrite(VmcsField::GuestFsBase, AsmReadMsr(Msr::Ia32FsBase));
		AsmVmWrite(VmcsField::GuestFsLimit, fs.Limit);
		AsmVmWrite(VmcsField::GuestFsArBytes, fs.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestGsSelector, gs.Selector);
		AsmVmWrite(VmcsField::GuestGsBase, AsmReadMsr(Msr::Ia32GsBase));
		AsmVmWrite(VmcsField::GuestGsLimit, gs.Limit);
		AsmVmWrite(VmcsField::GuestGsArBytes, gs.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestLdtrSelector, ldt.Selector);
		AsmVmWrite(VmcsField::GuestLdtrBase, ldt.BaseAddress);
		AsmVmWrite(VmcsField::GuestLdtrLimit, ldt.Limit);
		AsmVmWrite(VmcsField::GuestLdtrArBytes, ldt.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestTrSelector, tr.Selector);
		AsmVmWrite(VmcsField::GuestTrBase, tr.BaseAddress);
		AsmVmWrite(VmcsField::GuestTrLimit, tr.Limit);
		AsmVmWrite(VmcsField::GuestTrArBytes, tr.AccessRights.Value);

		AsmVmWrite(VmcsField::GuestGdtrBase, gdtr.Base);
		AsmVmWrite(VmcsField::GuestGdtrLimit, gdtr.Limit);
		AsmVmWrite(VmcsField::GuestIdtrBase, idtr.Base);
		AsmVmWrite(VmcsField::GuestIdtrLimit, idtr.Limit);

		AsmVmWrite(VmcsField::GuestIa32Debugctl, AsmReadMsr(Msr::Ia32Debugctl));
		AsmVmWrite(VmcsField::GuestSysenterCs, AsmReadMsr(Msr::Ia32SysenterCs));
		AsmVmWrite(VmcsField::GuestSysenterEsp, AsmReadMsr(Msr::Ia32SysenterEsp));
		AsmVmWrite(VmcsField::GuestSysenterEip, AsmReadMsr(Msr::Ia32SysenterEip));
		AsmVmWrite(VmcsField::VmcsLinkPointer, ~0ULL);
	}

	// Host-state Area
	{
		AsmVmWrite(VmcsField::HostCr0, AsmReadCr0());
		AsmVmWrite(VmcsField::HostCr3, gSystemCr3);
		AsmVmWrite(VmcsField::HostCr4, AsmReadCr4());

		auto vmm_stack = MmAllocateContiguousMemory(VmmStackSize, MaxPhysicalAddress());
		auto vmm_stack_base = reinterpret_cast<usize>(vmm_stack) + VmmStackSize;
		RtlSecureZeroMemory(vmm_stack, VmmStackSize);

		auto pvcpu =
			reinterpret_cast<PVCPU*>(
				reinterpret_cast<usize>(vmm_stack_base) - sizeof(usize)
				);

		*pvcpu = vcpu;

		auto vmm_rsp_initial = ALIGN_DOWN_BY(vmm_stack_base - sizeof(usize), 16);

		Logger::Log("HostRsp -> %llx\n", vmm_rsp_initial);
		Logger::Log("VCPU Pointer -> %llx\n", pvcpu);

		AsmVmWrite(VmcsField::HostRsp, vmm_rsp_initial);
		AsmVmWrite(VmcsField::HostRip, (usize)AsmVmmEntryPoint);

		AsmVmWrite(VmcsField::HostCsSelector, cs.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostSsSelector, ss.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostDsSelector, ds.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostEsSelector, es.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostFsSelector, fs.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostGsSelector, gs.Selector & 0xF8);
		AsmVmWrite(VmcsField::HostTrSelector, tr.Selector & 0xF8);

		AsmVmWrite(VmcsField::HostFsBase, AsmReadMsr(Msr::Ia32FsBase));
		AsmVmWrite(VmcsField::HostGsBase, AsmReadMsr(Msr::Ia32GsBase));
		AsmVmWrite(VmcsField::HostTrBase, tr.BaseAddress);
		AsmVmWrite(VmcsField::HostGdtrBase, gdtr.Base);
		AsmVmWrite(VmcsField::HostIdtrBase, idtr.Base);

		AsmVmWrite(VmcsField::HostIa32SysenterCs, AsmReadMsr(Msr::Ia32SysenterCs));
		AsmVmWrite(VmcsField::HostIa32SysenterEsp, AsmReadMsr(Msr::Ia32SysenterEsp));
		AsmVmWrite(VmcsField::HostIa32SysenterEip, AsmReadMsr(Msr::Ia32SysenterEip));
	}

	// VMX Controls
	{
		auto AdjustControls = [](Msr Msr, u32 Value) -> u32 {
			auto msr_value = AsmReadMsr(Msr);
			Value &= (msr_value >> 32);
			Value |= (msr_value & 0xff'ff'ff'ff);
			return Value;
			};

		VMX_PRIMARY_CONTROLS vmx_primary_controls = {};
		vmx_primary_controls.UseMsrBitmaps = true;
		vmx_primary_controls.ActivateSecondaryControls = true;
		AsmVmWrite(VmcsField::CpuBasedVmExecControl,
			AdjustControls(Msr::Ia32VmxTrueProcBasedCtls, vmx_primary_controls.Value));

		VMX_SECONDARY_CONTROLS vmx_secondary_controls = {};
		vmx_secondary_controls.EnableXSAVES = true;
		vmx_secondary_controls.EnableInvpcid = true;
		vmx_secondary_controls.EnableRdtscp = true;
		vmx_secondary_controls.EnableVpid = true;
		vmx_secondary_controls.EnableEpt = true;
		AsmVmWrite(VmcsField::SecondaryVmExecControl,
			AdjustControls(Msr::Ia32VmxProcBasedCtls2, vmx_secondary_controls.Value));

		VMX_PIN_CONTROLS vmx_pin_controls = {};
		AsmVmWrite(VmcsField::PinBasedVmExecControl,
			AdjustControls(Msr::Ia32VmxTruePinbasedCtls, vmx_pin_controls.Value));

		VMX_ENTRY_CONTROLS vmx_entry_controls = {};
		vmx_entry_controls.Ia32eModeGuest = true;
		AsmVmWrite(VmcsField::VmEntryControls,
			AdjustControls(Msr::Ia32VmxTrueEntryCtls, vmx_entry_controls.Value));

		VMX_EXIT_CONTROLS vmx_exit_controls = {};
		vmx_exit_controls.HostAddressSpaceSize = true;
		AsmVmWrite(VmcsField::VmExitControls,
			AdjustControls(Msr::Ia32VmxTrueExitCtls, vmx_exit_controls.Value));
	}

	// Exception Bitmaps
	{
		AsmVmWrite(VmcsField::ExceptionBitmap, 1ul << static_cast<u32>(InterruptVector::BreakpointException));
	}

	auto msr_bitmap = MmAllocateContiguousMemory(PAGE_SIZE, MaxPhysicalAddress());
	auto msr_bitmap_physc = MmGetPhysicalAddress(msr_bitmap).QuadPart;
	RtlSecureZeroMemory(msr_bitmap, PAGE_SIZE);
	AsmVmWrite(VmcsField::MsrBitmap, msr_bitmap_physc);

	if (gVmLaunchPreCallback)
	{
		gVmLaunchPreCallback(vcpu);
	}

	AsmVmLaunch();
}

PVCPU
VmmGetVCPU(PVOID InitialRsp)
{
	auto vmm_stack_base = reinterpret_cast<usize>(InitialRsp) + sizeof(GUEST_GP_REGISTER_CONTEXT);
	auto vcpu = *reinterpret_cast<PVCPU*>(vmm_stack_base + 8);
	return vcpu;
}

bool
VmmExitHandler(PVOID InitialRsp)
{
	auto vm_exit_reason = static_cast<VmxExitReason>(AsmVmRead(VmcsField::VmExitReason) & 0xFFFF);

	GUEST_CONTEXT guest_context =
	{
		reinterpret_cast<PGUEST_GP_REGISTER_CONTEXT>(InitialRsp),
		{ AsmVmRead(VmcsField::GuestRflags) },
		AsmVmRead(VmcsField::GuestRip),
	};

	auto vcpu = VmmGetVCPU(InitialRsp);

	bool advance_rip = true;
	auto vm_continue = VmxExitHandlers[vm_exit_reason](vcpu, &guest_context, &advance_rip);

	if (advance_rip)
	{
		AsmVmWrite(VmcsField::GuestRip,
			AsmVmRead(VmcsField::GuestRip) + AsmVmRead(VmcsField::VmExitInstructionLen));
	}

	return vm_continue;
}

void VmmDisableVmx()
{
	CR4 cr4{ AsmReadCr4() };
	cr4.VMXE = false;
	AsmWriteCr4(cr4.Value);
}

void VmmOverrideVmExitHandler(VmxExitReason VmExitReason, TVmExitHandler Handler)
{
	VmxExitHandlers[VmExitReason] = Handler;
}

void VmmRegisterVmLaunchPreCallback(TVmLaunchPreCallback VmLaunchPreCallback)
{
	gVmLaunchPreCallback = VmLaunchPreCallback;
}

void VmmEnableMTF()
{
	VMX_PRIMARY_CONTROLS vmx_primary_controls{ static_cast<u32>(AsmVmRead(VmcsField::CpuBasedVmExecControl)) };
	vmx_primary_controls.MonitorTrapFlag = 1;
	AsmVmWrite(VmcsField::CpuBasedVmExecControl, vmx_primary_controls.Value);
}

void VmmDisableMTF()
{
	VMX_PRIMARY_CONTROLS vmx_primary_controls{ static_cast<u32>(AsmVmRead(VmcsField::CpuBasedVmExecControl)) };
	vmx_primary_controls.MonitorTrapFlag = 0;
	AsmVmWrite(VmcsField::CpuBasedVmExecControl, vmx_primary_controls.Value);
}

NTSTATUS VmStart(PVOID Context)
{
	auto ok = AsmInitializeVm(VmmInitializeVm, Context);

	if (!ok)
	{
		return STATUS_UNSUCCESSFUL;
	}

	return STATUS_SUCCESS;
}

NTSTATUS VmStop(PVOID Context)
{
	UNREFERENCED_PARAMETER(Context);

	PVCPU vcpu = nullptr;
	AsmVmCall(static_cast<u32>(HypercallNumber::StopVmm), &vcpu);
	VmmDisableVmx();

	if (vcpu)
	{
		EptFree(reinterpret_cast<PEPT_COMMON_ENTRY>(vcpu->pml4), 4);
		ExFreePool(vcpu);
	}

	return STATUS_SUCCESS;
}