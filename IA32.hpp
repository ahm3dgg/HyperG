#pragma once

#include "Types.hpp"

#pragma warning(disable : 4201)

#pragma pack(push, 1)
typedef struct _DESCRIPTOR_TABLE_REGISTER
{
	u16 Limit;
	usize Base;
} DESCRIPTOR_TABLE_REGISTER, * PDESCRIPTOR_TABLE_REGISTER;
#pragma pack(pop)

typedef union _SEGMENT_DESCRIPTOR
{
	u64 Value;

	struct
	{
		u64 SegmentLimitLow : 16;
		u64 BaseAddressLow : 16;
		u64 BaseAddressMid : 8;
		u64 SegmentType : 4;
		u64 DescriptorType : 1;
		u64 DPL : 2;
		u64 Present : 1;
		u64 SegmentLimitHigh : 4;
		u64 Available : 1;
		u64 LongMode : 1;
		u64 DefaultOpsize : 1;
		u64 Granularity : 1;
		u64 BaseAddressHigh : 8;
	};

}SEGMENT_DESCRIPTOR, * PSEGMENT_DESCRIPTOR;

typedef union _SEGMENT_DESCRIPTOR_ACCESS_RIGHTS
{
	u64 Value;

	struct
	{
		u64 SegmentType : 4;
		u64 DescriptorType : 1;
		u64 DPL : 2;
		u64 Present : 1;
		u64 Reserved1 : 4;
		u64 Available : 1;
		u64 LongMode : 1;
		u64 DefaultOpSize : 1;
		u64 Granularity : 1;
		u64 Unusable : 1;
		u64 Reserved2 : 15;
	};

}SEGMENT_DESCRIPTOR_ACCESS_RIGHTS, * PSEGMENT_DESCRIPTOR_ACCESS_RIGHTS;

typedef struct _VMX_SEGMENT_DESCRIPTOR
{
	u16 Selector;
	u64 BaseAddress;
	u32 Limit;
	SEGMENT_DESCRIPTOR_ACCESS_RIGHTS AccessRights;
} VMX_SEGMENT_DESCRIPTOR, * PVMX_DESCRIPTOR;


typedef union _SEGMENT_SELECTOR
{
	u16 Value;

	struct
	{
		u16 RPL : 2;
		u16 TI : 1;
		u16 Index : 13;
	};

}SEGMENT_SELECTOR, * PSEGMENT_SELECTOR;

typedef struct _VM_HEADER
{
	union
	{
		u32 Value;

		struct
		{
			u32 RevisionId : 31;
			u32 ShadowVmcsIndicator : 1;
		} Bits;
	};
} VM_HEADER, * PVM_HEADER;

typedef struct _VMCS
{
	VM_HEADER Header;
	u32 AbortIndicator;
	u8 Data[0x1000 - sizeof(Header) - sizeof(AbortIndicator)];
}VMCS, * PVMCS;

typedef struct _VMXON_REGION
{
	VM_HEADER Header;
	u32 Reserved0;
	u8 Data[0x1000 - sizeof(Header)];
}VMXON_REGION, * PVMXON_REGION;

typedef union _IA32_VMX_BASIC
{
	u64 Value;

	struct
	{
		u64 RevisionId : 31;
		u64 MustBeZero : 1;
		u64 RegionSize : 13;
		u64 Reserved1 : 3;
		u64 PhysAddrWidth32 : 1;
		u64 DualMonitorSmm : 1;
		u64 MemoryType : 4;
		u64 InsOutsInfo : 1;
		u64 TrueControls : 1;
		u64 HwExceptionNoErr : 1;
		u64 Reserved2 : 7;
	};
} IA32_VMX_BASIC, * PIA32_VMX_BASIC;

typedef union _IA32_FEATURE_CONTROL
{
	u64 Value;
	struct
	{
		u64 Lock : 1;
		u64 VmxInsideSmx : 1;
		u64 VmxOutsideSmx : 1;
		u64 Reserved1 : 5;
		u64 SenterLocal : 7;
		u64 SenterGlobal : 1;
		u64 Reserved2 : 1;
		u64 SgxLaunchCtl : 1;
		u64 SgxGlobal : 1;
		u64 Reserved3 : 1;
		u64 LmceEnable : 1;
		u64 Reserved4 : 43;
	};
} IA32_FEATURE_CONTROL, * PIA32_FEATURE_CONTROL;

typedef union _VMX_PIN_CONTROLS
{
	u32 Value;

	struct
	{
		u32 ExternalInterruptExiting : 3;
		u32 NmiExiting : 2;
		u32 VirtualNMIs : 1;
		u32 ActiveVmxPremptionTimer : 1;
		u32 ProcessPostedInterrupts : 1;
	};

}VMX_PIN_CONTROLS, * PVMX_PIN_CONTROLS;

typedef union _VMX_PRIMARY_CONTROLS
{
	u32 Value;

	struct
	{
		u32 Reserved0 : 2;
		u32 InterruptWindowExiting : 1;
		u32 UseTscOffsetting : 1;
		u32 Reserved1 : 3;
		u32 HltExiting : 1;
		u32 Reserved2 : 1;
		u32 InvlpgExiting : 1;
		u32 MwaitExiting : 1;
		u32 RdpmcExiting : 1;
		u32 RdtscExiting : 1;
		u32 Reserved3 : 2;
		u32 Cr3LoadExiting : 1;
		u32 Cr3StoreExiting : 1;
		u32 Reserved4 : 2;
		u32 Cr8LoadExiting : 1;
		u32 Cr8StoreExiting : 1;
		u32 UseTprShadow : 1;
		u32 NmiWindowExiting : 1;
		u32 MovDrExiting : 1;
		u32 UnconditionalIoExiting : 1;
		u32 UseIoBitmaps : 1;
		u32 Reserved5 : 1;
		u32 MonitorTrapFlag : 1;
		u32 UseMsrBitmaps : 1;
		u32 MonitorExiting : 1;
		u32 PauseExiting : 1;
		u32 ActivateSecondaryControls : 1;
	};

}VMX_PRIMARY_CONTROLS, * PVMX_PRIMARY_CONTROLS;

typedef union _VMX_SECONDARY_CONTROLS
{
	u32 Value;

	struct
	{
		u32 VirtualizeApicAccesses : 1;
		u32 EnableEpt : 1;
		u32 DescriptorTableExiting : 1;
		u32 EnableRdtscp : 1;
		u32 VirtualizeX2apic : 1;
		u32 EnableVpid : 1;
		u32 WbinvdExiting : 1;
		u32 UnrestrictedGuest : 1;
		u32 ApicRegisterVirtualization : 1;
		u32 VirtualInterruptDelivery : 1;
		u32 PauseLoopExiting : 1;
		u32 RdrandExiting : 1;
		u32 EnableInvpcid : 1;
		u32 EnableVmfunc : 1;
		u32 VmcsShadowing : 1;
		u32 EnableEnclsExiting : 1;
		u32 RdseedExiting : 1;
		u32 EnablePml : 1;
		u32 UseVirtualizationException : 1;
		u32 ConcealVmxFromPt : 1;
		u32 EnableXSAVES : 1;
		u32 PasidTranslation : 1;
		u32 EptModeBasedExecuteControl : 1;
		u32 EptSubpageWritePerms : 1;
		u32 IntelPTUseGPA : 1;
		u32 UseTscScaling : 1;
		u32 EnableUserWaitAndPause : 1;
		u32 EnablePConfig : 1;
		u32 VmmBusLockDetection : 1;
		u32 InstructionTimeout : 1;
	};

}VMX_SECONDARY_CONTROLS, * PVMX_SECONDARY_CONTROLS;

typedef union _VMX_EXIT_CONTROLS
{
	u32 Value;

	struct
	{
		u32 Reserved0 : 2;
		u32 SaveDbgControls : 1;
		u32 Reserved1 : 6;
		u32 HostAddressSpaceSize : 1;
		u32 Reserved2 : 2;
		u32 LoadIa32PerfGlobalControl : 1;
		u32 Reserved3 : 2;
		u32 AckInterruptOnExit : 1;
		u32 Reserved4 : 2;
		u32 SaveIa32Pat : 1;
		u32 LoadIa32Pat : 1;
		u32 SaveIa32Efer : 1;
		u32 LoadIa32Efer : 1;
		u32 SaveVmxPreemptionTimerValue : 1;
		u32 ClearIa32Bndcfgs : 1;
		u32 ConcealVmxFromPt : 1;
	};

}VMX_EXIT_CONTROLS, * PVMX_EXIT_CONTROLS;

typedef union _VMX_ENTRY_CONTROLS
{
	u32 Value;

	struct
	{
		u32 Reserved0 : 2;
		u32 LoadDbgControls : 1;
		u32 Reserved1 : 6;
		u32 Ia32eModeGuest : 1;
		u32 EntryToSmm : 1;
		u32 DeactivateDualMonitorTreatment : 1;
		u32 Reserved2 : 1;
		u32 LoadIa32PerfGlobalControl : 1;
		u32 LoadIa32Pat : 1;
		u32 LoadIa32Efer : 1;
		u32 LoadIa32Bndcfgs : 1;
		u32 ConcealVmxFromPt : 1;
	};

}VMX_ENTRY_CONTROLS, * PVMX_ENTRY_CONTROLS;

typedef union _CR0
{
	u64 Value;

	struct
	{
		u64 PE : 1;
		u64 MP : 1;
		u64 EM : 1;
		u64 TS : 1;
		u64 ET : 1;
		u64 NE : 1;
		u64 Reserved1 : 10;
		u64 WP : 1;
		u64 Reserved2 : 1;
		u64 AM : 1;
		u64 Reserved3 : 10;
		u64 NW : 1;
		u64 CD : 1;
		u64 PG : 1;
		u64 Reserved4 : 32;
	};
} CR0, * PCR0;

typedef union _CR4
{
	u64 Value;

	struct
	{
		u64 VME : 1;
		u64 PVI : 1;
		u64 TSD : 1;
		u64 DE : 1;
		u64 PSE : 1;
		u64 PAE : 1;
		u64 MCE : 1;
		u64 PGE : 1;
		u64 PCE : 1;
		u64 OSFXSR : 1;
		u64 OSXMMEXCPT : 1;
		u64 UMIP : 1;
		u64 LA57 : 1;
		u64 VMXE : 1;
		u64 SMXE : 1;
		u64 Reserved1 : 1;
		u64 FSGSBASE : 1;
		u64 PCIDE : 1;
		u64 OSXSAVE : 1;
		u64 KL : 1;
		u64 SMEP : 1;
		u64 SMAP : 1;
		u64 PKE : 1;
		u64 CET : 1;
		u64 PKS : 1;
		u64 Reserved2 : 39;
	};
} CR4, * PCR4;

typedef union _RFLAGS
{
	u64 Value;

	struct
	{
		u64 CF : 1;
		u64 Reserved1 : 1;
		u64 PF : 1;
		u64 Reserved2 : 1;
		u64 AF : 1;
		u64 Reserved3 : 1;
		u64 ZF : 1;
		u64 SF : 1;
		u64 TF : 1;
		u64 IF : 1;
		u64 DF : 1;
		u64 OF : 1;
		u64 Iopl : 2;
		u64 NT : 1;
		u64 Reserved4 : 1;
		u64 RF : 1;
		u64 VM : 1;
		u64 AC : 1;
		u64 VIF : 1;
		u64 VIP : 1;
		u64 Id : 1;
		u64 Reserved5 : 10;
	};

}RFLAGS, * PRFLAGS;

typedef union _VIRTUAL_ADDRESS
{
	u64 Value;

	struct
	{
		u64 Offset : 12;
		u64 PageTableIndex : 9;
		u64 PageDirectoryIndex : 9;
		u64 PageDirectoryPointerIndex : 9;
		u64 PML4Index : 9;
	}_4KB;

	struct
	{
		u64 Offset : 21;
		u64 PageDirectoryIndex : 9;
		u64 PageDirectoryPointerIndex : 9;
		u64 PML4Index : 9;
	}_2MB;

	struct
	{
		u64 Offset : 30;
		u64 PageDirectoryPointerIndex : 9;
		u64 PML4Index : 9;
	}_1GB;

} GUEST_PHYSICAL_ADDRESS, * PGUEST_PHYSICAL_ADDRESS, VIRTUAL_ADDRESS, * PVIRTUAL_ADDRESS;

typedef union _MTRR_CAPABILITIES
{
	u64 Value;

	struct
	{
		u64 VarCnt : 8;
		u64 FixedSupported : 1;
		u64 Reserved : 1;
		u64 WcSupported : 1;
		u64 SmrrSupported : 1;
		u64 Reserved_2 : 52;
	};

} MTRR_CAPABILITIES, * PMTRR_CAPABILITIES;

typedef union _MTRR_DEFAULT_TYPE
{
	u64 Value;

	struct
	{
		u64 DefaultMemoryType : 8;
		u64 Reserved : 2;
		u64 FixedMtrrsEnabled : 1;
		u64 MtrrsEnabled : 1;
	};

}MTRR_DEFAULT_TYPE, * PMTRR_DEFAULT_TYPE;

typedef union _MTRR_VARIABLE_BASE
{
	u64 Value;

	struct
	{
		u64 Type : 8;
		u64 Reserved : 4;
		u64 PhysBase : 36;
		u64 Reserved2 : 16;
	};

} MTRR_VARIABLE_BASE, * PMTRR_VARIABLE_BASE;

typedef union _MTRR_VARIABLE_MASK
{
	u64 Value;

	struct
	{
		u64 Reserved : 11;
		u64 Enabled : 1;
		u64 PhysMask : 36;
		u64 Reserved2 : 16;
	};

} MTRR_VARIABLE_MASK, * PMTRR_VARIABLE_MASK;

typedef union _EPT_EPTP
{
	u64 Value;

	struct
	{
		u64 Type : 3;
		u64 PageWalkLength : 3;
		u64 EnableAccessAndDirtyFlags : 1;
		u64 Reserved : 5;
		u64 PageFrameNumber : 36;
		u64 ReservedHigh : 16;
	};

} EPT_EPTP, * PEPT_EPTP;

typedef union _EPT_PML4E
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Reserved : 5;
		u64 Accessed : 1;
		u64 SoftwareUse : 1;
		u64 UserModeExecute : 1;
		u64 SoftwareUse2 : 1;
		u64 PageFrameNumber : 36;
		u64 ReservedHigh : 4;
		u64 SoftwareUseHigh : 12;
	};

} EPT_PML4E, * PEPT_EPML4E;

typedef union _EPT_PDPTE
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Reserved : 5;
		u64 Accessed : 1;
		u64 SoftwareUse : 1;
		u64 UserModeExecute : 1;
		u64 SoftwareUse2 : 1;
		u64 PageFrameNumber : 36;
		u64 ReservedHigh : 4;
		u64 SoftwareUseHigh : 12;
	};

} EPT_PDPTE, * PEPT_PDPTE;

typedef union _EPT_LARGE_PDPTE
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Type : 3;
		u64 IgnorePat : 1;
		u64 Large : 1;
		u64 Accessed : 1;
		u64 Dirty : 1;
		u64 UserModeExecute : 1;
		u64 SoftwareUse : 1;
		u64 Reserved : 18;
		u64 PageFrameNumber : 18;
		u64 ReservedHigh : 4;
		u64 SoftwareUseHigh : 11;
		u64 SupressVme : 1;
	};

} EPT_LARGE_PDPTE, * PEPT_LARGE_PDPTE;

typedef union _EPT_PDE
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Reserved1 : 4;
		u64 MustBeZero : 1;
		u64 Accessed : 1;
		u64 Ignored1 : 1;
		u64 UserModeExecute : 1;
		u64 Ignored2 : 1;
		u64 PageFrameNumber : 36;
		u64 Reserved2 : 4;
		u64 Ignored3 : 12;
	};

} EPT_PDE, * PEPT_PDE;

typedef union _EPT_LARGE_PDE
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Type : 3;
		u64 IgnorePat : 1;
		u64 Large : 1;
		u64 Accessed : 1;
		u64 Dirty : 1;
		u64 UserModeExecute : 1;
		u64 SoftwareUse : 1;
		u64 Reserved : 9;
		u64 PageFrameNumber : 27;
		u64 ReservedHigh : 4;
		u64 SoftwareUseHigh : 11;
		u64 SupressVme : 1;
	};

} EPT_LARGE_PDE, * PEPT_LARGE_PDE;

typedef union _EPT_PTE
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Type : 3;
		u64 IgnorePat : 1;
		u64 Reserved1 : 1;
		u64 Accessed : 1;
		u64 Dirty : 1;
		u64 UserModeExecute : 1;
		u64 SoftwareUse : 1;
		u64 PageFrameNumber : 36;
		u64 ReservedHigh : 4;
		u64 SoftwareUseHigh : 11;
		u64 SupressVme : 1;
	};

} EPT_PTE, * PEPT_PTE;

typedef union _EPT_COMMON_ENTRY
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 MemoryType : 3;
		u64 Reserved1 : 6;
		u64 PageFrameNumber : 36;
		u64 Reserved2 : 16;
	};

} EPT_COMMON_ENTRY, * PEPT_COMMON_ENTRY;

typedef union _EPT_EXIT_QUALIFICATION
{
	u64 Value;

	struct
	{
		u64 Read : 1;
		u64 Write : 1;
		u64 Execute : 1;
		u64 Readable : 1;
		u64 Writeable : 1;
		u64 Executable : 1;
		u64 ValidGuestLinearAddress : 1;
		u64 CausedByTranslation : 1;
		u64 ReadableWriteablePage : 1;
		u64 NmiBlocking : 1;
	};

} EPT_EXIT_QUALIFICATION, * PEPT_EXIT_QUALIFICATION;

typedef struct _INV_EPT_DESCRIPTOR
{
	PEPT_EPTP EptPointer;
	u64 Reserved1;
} INV_EPT_DESCRIPTOR, * PINV_EPT_DESCRIPTOR;

enum class InvEptType : u32 
{
	SingleContextInvalidation = 1,
	GlobalInvalidation = 2,
};

typedef union _VM_EXIT_INTERRUPT_INFO
{
	u32 Value;

	struct
	{
		u32 Vector : 8;
		u32 InterruptType : 3;
		u32 ErrorCodeValid : 1;
		u32 NmiBlocking : 1;
		u32 Reserved : 18;
		u32 Valid : 1;
	};

} VM_EXIT_INTERRUPT_INFO, * PVM_EXIT_INTERRUPT_INFO;

enum class InterruptType
{
	ExternalInterrupt = 0,
	Reserved,
	NonMaskableInterrupt,
	HardwareException,
	SoftwareInterrupt,
	PrivilegedSoftwareException,
	SoftwareException,
	OtherEvent
};

enum class InterruptVector
{
	DivideErrorException = 0,
	DebugException,
	NmiInterrupt,
	BreakpointException,
	OverflowException,
	BoundRangeExceededException,
	InvalidOpcodeException,
	DeviceNotAvailableException,
	DoubleFaultException,
	CoprocessorSegmentOverrun,
	InvalidTssException,
	SegmentNotPresent,
	StackFaultException,
	GeneralProtectionException,
	PageFaultException,
	x87FpuFloatingPointError,
	AlignmentCheckException,
	MachineCheckException,
	SimdFloatingPointException,
	VirtualizationException,
};

enum class InterruptVectorMask
{
	DivideErrorException		= 1 << 0,
	DebugException				= 1 << 1,
	NmiInterrupt				= 1 << 2,
	BreakpointException			= 1 << 3,
	OverflowException			= 1 << 4,
	BoundRangeExceededException	= 1 << 5,
	InvalidOpcodeException		= 1 << 6,
	DeviceNotAvailableException	= 1 << 7,
	DoubleFaultException		= 1 << 8,
	CoprocessorSegmentOverrun	= 1 << 9,
	InvalidTssException			= 1 << 10,
	SegmentNotPresent			= 1 << 11,
	StackFaultException			= 1 << 12,
	GeneralProtectionException	= 1 << 13,
	PageFaultException			= 1 << 14,
	x87FpuFloatingPointError	= 1 << 15,
	AlignmentCheckException		= 1 << 16,
	MachineCheckException		= 1 << 17,
	SimdFloatingPointException	= 1 << 18,
	VirtualizationException		= 1 << 19,
};

enum class VmxExitReason : u16 
{
	ExceptionOrNmi = 0,
	ExternalInterrupt = 1,
	TripleFault = 2,
	Init = 3,
	Sipi = 4,
	IoSmi = 5,
	OtherSmi = 6,
	PendingInterrupt = 7,
	NmiWindow = 8,
	TaskSwitch = 9,
	Cpuid = 10,
	GetSec = 11,
	Hlt = 12,
	Invd = 13,
	Invlpg = 14,
	Rdpmc = 15,
	Rdtsc = 16,
	Rsm = 17,
	Vmcall = 18,
	Vmclear = 19,
	Vmlaunch = 20,
	Vmptrld = 21,
	Vmptrst = 22,
	Vmread = 23,
	Vmresume = 24,
	Vmwrite = 25,
	Vmoff = 26,
	Vmon = 27,
	CrAccess = 28,
	DrAccess = 29,
	IoInstruction = 30,
	MsrRead = 31,
	MsrWrite = 32,
	InvalidGuestState = 33,
	MsrLoading = 34,
	Undefined35 = 35,
	MwaitInstruction = 36,
	MonitorTrapFlag = 37,
	Undefined38 = 38,
	MonitorInstruction = 39,
	PauseInstruction = 40,
	MachineCheck = 41,
	Undefined42 = 42,
	TprBelowThreshold = 43,
	ApicAccess = 44,
	VirtualizedEoi = 45,
	GdtrOrIdtrAccess = 46,
	LdtrOrTrAccess = 47,
	EptViolation = 48,
	EptMisconfig = 49,
	Invept = 50,
	Rdtscp = 51,
	VmxPreemptionTime = 52,
	Invvpid = 53,
	Wbinvd = 54,
	Xsetbv = 55,
	ApicWrite = 56,
	Rdrand = 57,
	Invpcid = 58,
	Vmfunc = 59,
	Undefined60 = 60,
	Rdseed = 61,
	Undefined62 = 62,
	Xsaves = 63,
	Xrstors = 64,
	Unwait = 67,
	Tpause = 68,
};

enum class VmxInstructionError 
{
	VmcallInVmxRootOperation = 1,
	VmclearInvalidAddress = 2,
	VmclearVmxonPoiner = 3,
	VmlaunchNonclearVmcs = 4,
	VmresumeNonlaunchedVmcs = 5,
	VmresumeAfterVmxoff = 6,
	EntryInvalidControlField = 7,
	EntryInvalidHostStateField = 8,
	VmptrldInvalidAddress = 9,
	VmptrldVmxonPointer = 10,
	VmptrldIncorrectVmcsRevisionId = 11,
	UnsupportedVmcsComponent = 12,
	VmwriteReadOnlyVmcsComponent = 13,
	VmxonInVmxRootOperation = 15,
	EntryInvalidExecutiveVmcsPointer = 16,
	EntryNonlaunchedExecutiveVmcs = 17,
	EntryExecutiveVmcsPointerNonVmxonPointer = 18,
	VmcallNonClearVmcs = 19,
	VmcallInvalidVmExitControlFields = 20,
	VmcallIncorrectMsegRevisionId = 22,
	VmxoffUnderDualMonitorTreatmentOfSmisAndSmm = 23,
	VmcallInvalidSmmMonitorFeatures = 24,
	EntryInvalidVmExecutionControlFieldsInExecutiveVmcs = 25,
	EntryEventsBlockedByMovSs = 26,
	InvalidOperandToInveptInvvpid = 28,
};

enum class VmcsField : u32 
{
	VirtualProcessorId = 0x00000000,
	PostedInterruptNotification = 0x00000002,
	EptpIndex = 0x00000004,
	GuestEsSelector = 0x00000800,
	GuestCsSelector = 0x00000802,
	GuestSsSelector = 0x00000804,
	GuestDsSelector = 0x00000806,
	GuestFsSelector = 0x00000808,
	GuestGsSelector = 0x0000080a,
	GuestLdtrSelector = 0x0000080c,
	GuestTrSelector = 0x0000080e,
	GuestInterruptStatus = 0x00000810,
	PmlIndex = 0x00000812,
	HostEsSelector = 0x00000c00,
	HostCsSelector = 0x00000c02,
	HostSsSelector = 0x00000c04,
	HostDsSelector = 0x00000c06,
	HostFsSelector = 0x00000c08,
	HostGsSelector = 0x00000c0a,
	HostTrSelector = 0x00000c0c,
	IoBitmapA = 0x00002000,
	IoBitmapAHigh = 0x00002001,
	IoBitmapB = 0x00002002,
	IoBitmapBHigh = 0x00002003,
	MsrBitmap = 0x00002004,
	MsrBitmapHigh = 0x00002005,
	VmExitMsrStoreAddr = 0x00002006,
	VmExitMsrStoreAddrHigh = 0x00002007,
	VmExitMsrLoadAddr = 0x00002008,
	VmExitMsrLoadAddrHigh = 0x00002009,
	VmEntryMsrLoadAddr = 0x0000200a,
	VmEntryMsrLoadAddrHigh = 0x0000200b,
	ExecutiveVmcsPointer = 0x0000200c,
	ExecutiveVmcsPointerHigh = 0x0000200d,
	TscOffset = 0x00002010,
	TscOffsetHigh = 0x00002011,
	VirtualApicPageAddr = 0x00002012,
	VirtualApicPageAddrHigh = 0x00002013,
	ApicAccessAddr = 0x00002014,
	ApicAccessAddrHigh = 0x00002015,
	EptPointer = 0x0000201a,
	EptPointerHigh = 0x0000201b,
	EoiExitBitmap0 = 0x0000201c,
	EoiExitBitmap0High = 0x0000201d,
	EoiExitBitmap1 = 0x0000201e,
	EoiExitBitmap1High = 0x0000201f,
	EoiExitBitmap2 = 0x00002020,
	EoiExitBitmap2High = 0x00002021,
	EoiExitBitmap3 = 0x00002022,
	EoiExitBitmap3High = 0x00002023,
	EptpListAddress = 0x00002024,
	EptpListAddressHigh = 0x00002025,
	VmreadBitmapAddress = 0x00002026,
	VmreadBitmapAddressHigh = 0x00002027,
	VmwriteBitmapAddress = 0x00002028,
	VmwriteBitmapAddressHigh = 0x00002029,
	VirtualizationExceptionInfoAddress = 0x0000202a,
	VirtualizationExceptionInfoAddressHigh = 0x0000202b,
	XssExitingBitmap = 0x0000202c,
	XssExitingBitmapHigh = 0x0000202d,
	EnclsExitingBitmap = 0x0000202e,
	EnclsExitingBitmapHigh = 0x0000202f,
	TscMultiplier = 0x00002032,
	TscMultiplierHigh = 0x00002033,
	GuestPhysicalAddress = 0x00002400,
	GuestPhysicalAddressHigh = 0x00002401,
	VmcsLinkPointer = 0x00002800,
	VmcsLinkPointerHigh = 0x00002801,
	GuestIa32Debugctl = 0x00002802,
	GuestIa32DebugctlHigh = 0x00002803,
	GuestIa32Pat = 0x00002804,
	GuestIa32PatHigh = 0x00002805,
	GuestIa32Efer = 0x00002806,
	GuestIa32EferHigh = 0x00002807,
	GuestIa32PerfGlobalCtrl = 0x00002808,
	GuestIa32PerfGlobalCtrlHigh = 0x00002809,
	GuestPdptr0 = 0x0000280a,
	GuestPdptr0High = 0x0000280b,
	GuestPdptr1 = 0x0000280c,
	GuestPdptr1High = 0x0000280d,
	GuestPdptr2 = 0x0000280e,
	GuestPdptr2High = 0x0000280f,
	GuestPdptr3 = 0x00002810,
	GuestPdptr3High = 0x00002811,
	GuestIa32Bndcfgs = 0x00002812,
	GuestIa32BndcfgsHigh = 0x00002813,
	HostIa32Pat = 0x00002c00,
	HostIa32PatHigh = 0x00002c01,
	HostIa32Efer = 0x00002c02,
	HostIa32EferHigh = 0x00002c03,
	HostIa32PerfGlobalCtrl = 0x00002c04,
	HostIa32PerfGlobalCtrlHigh = 0x00002c05,
	PinBasedVmExecControl = 0x00004000,
	CpuBasedVmExecControl = 0x00004002,
	ExceptionBitmap = 0x00004004,
	PageFaultErrorCodeMask = 0x00004006,
	PageFaultErrorCodeMatch = 0x00004008,
	Cr3TargetCount = 0x0000400a,
	VmExitControls = 0x0000400c,
	VmExitMsrStoreCount = 0x0000400e,
	VmExitMsrLoadCount = 0x00004010,
	VmEntryControls = 0x00004012,
	VmEntryMsrLoadCount = 0x00004014,
	VmEntryIntrInfoField = 0x00004016,
	VmEntryExceptionErrorCode = 0x00004018,
	VmEntryInstructionLen = 0x0000401a,
	TprThreshold = 0x0000401c,
	SecondaryVmExecControl = 0x0000401e,
	PleGap = 0x00004020,
	PleWindow = 0x00004022,
	VmInstructionError = 0x00004400,
	VmExitReason = 0x00004402,
	VmExitIntrInfo = 0x00004404,
	VmExitIntrErrorCode = 0x00004406,
	IdtVectoringInfoField = 0x00004408,
	IdtVectoringErrorCode = 0x0000440a,
	VmExitInstructionLen = 0x0000440c,
	VmxInstructionInfo = 0x0000440e,
	GuestEsLimit = 0x00004800,
	GuestCsLimit = 0x00004802,
	GuestSsLimit = 0x00004804,
	GuestDsLimit = 0x00004806,
	GuestFsLimit = 0x00004808,
	GuestGsLimit = 0x0000480a,
	GuestLdtrLimit = 0x0000480c,
	GuestTrLimit = 0x0000480e,
	GuestGdtrLimit = 0x00004810,
	GuestIdtrLimit = 0x00004812,
	GuestEsArBytes = 0x00004814,
	GuestCsArBytes = 0x00004816,
	GuestSsArBytes = 0x00004818,
	GuestDsArBytes = 0x0000481a,
	GuestFsArBytes = 0x0000481c,
	GuestGsArBytes = 0x0000481e,
	GuestLdtrArBytes = 0x00004820,
	GuestTrArBytes = 0x00004822,
	GuestInterruptibilityInfo = 0x00004824,
	GuestActivityState = 0x00004826,
	GuestSmbase = 0x00004828,
	GuestSysenterCs = 0x0000482a,
	VmxPreemptionTimerValue = 0x0000482e,
	HostIa32SysenterCs = 0x00004c00,
	Cr0GuestHostMask = 0x00006000,
	Cr4GuestHostMask = 0x00006002,
	Cr0ReadShadow = 0x00006004,
	Cr4ReadShadow = 0x00006006,
	Cr3TargetValue0 = 0x00006008,
	Cr3TargetValue1 = 0x0000600a,
	Cr3TargetValue2 = 0x0000600c,
	Cr3TargetValue3 = 0x0000600e,
	ExitQualification = 0x00006400,
	IoRcx = 0x00006402,
	IoRsi = 0x00006404,
	IoRdi = 0x00006406,
	IoRip = 0x00006408,
	GuestLinearAddress = 0x0000640a,
	GuestCr0 = 0x00006800,
	GuestCr3 = 0x00006802,
	GuestCr4 = 0x00006804,
	GuestEsBase = 0x00006806,
	GuestCsBase = 0x00006808,
	GuestSsBase = 0x0000680a,
	GuestDsBase = 0x0000680c,
	GuestFsBase = 0x0000680e,
	GuestGsBase = 0x00006810,
	GuestLdtrBase = 0x00006812,
	GuestTrBase = 0x00006814,
	GuestGdtrBase = 0x00006816,
	GuestIdtrBase = 0x00006818,
	GuestDr7 = 0x0000681a,
	GuestRsp = 0x0000681c,
	GuestRip = 0x0000681e,
	GuestRflags = 0x00006820,
	GuestPendingDbgExceptions = 0x00006822,
	GuestSysenterEsp = 0x00006824,
	GuestSysenterEip = 0x00006826,
	HostCr0 = 0x00006c00,
	HostCr3 = 0x00006c02,
	HostCr4 = 0x00006c04,
	HostFsBase = 0x00006c06,
	HostGsBase = 0x00006c08,
	HostTrBase = 0x00006c0a,
	HostGdtrBase = 0x00006c0c,
	HostIdtrBase = 0x00006c0e,
	HostIa32SysenterEsp = 0x00006c10,
	HostIa32SysenterEip = 0x00006c12,
	HostRsp = 0x00006c14,
	HostRip = 0x00006c16
};

enum class Msr : u32 
{
	Ia32ApicBase = 0x01B,

	Ia32FeatureControl = 0x03A,

	Ia32SysenterCs = 0x174,
	Ia32SysenterEsp = 0x175,
	Ia32SysenterEip = 0x176,

	Ia32Debugctl = 0x1D9,

	Ia32MtrrCap = 0xFE,
	Ia32MtrrDefType = 0x2FF,
	Ia32MtrrPhysBaseN = 0x200,
	Ia32MtrrPhysMaskN = 0x201,
	Ia32MtrrFix64k00000 = 0x250,
	Ia32MtrrFix16k80000 = 0x258,
	Ia32MtrrFix16kA0000 = 0x259,
	Ia32MtrrFix4kC0000 = 0x268,
	Ia32MtrrFix4kC8000 = 0x269,
	Ia32MtrrFix4kD0000 = 0x26A,
	Ia32MtrrFix4kD8000 = 0x26B,
	Ia32MtrrFix4kE0000 = 0x26C,
	Ia32MtrrFix4kE8000 = 0x26D,
	Ia32MtrrFix4kF0000 = 0x26E,
	Ia32MtrrFix4kF8000 = 0x26F,

	Ia32VmxBasic = 0x480,
	Ia32VmxPinbasedCtls = 0x481,
	Ia32VmxProcBasedCtls = 0x482,
	Ia32VmxExitCtls = 0x483,
	Ia32VmxEntryCtls = 0x484,
	Ia32VmxMisc = 0x485,
	Ia32VmxCr0Fixed0 = 0x486,
	Ia32VmxCr0Fixed1 = 0x487,
	Ia32VmxCr4Fixed0 = 0x488,
	Ia32VmxCr4Fixed1 = 0x489,
	Ia32VmxVmcsEnum = 0x48A,
	Ia32VmxProcBasedCtls2 = 0x48B,
	Ia32VmxEptVpidCap = 0x48C,
	Ia32VmxTruePinbasedCtls = 0x48D,
	Ia32VmxTrueProcBasedCtls = 0x48E,
	Ia32VmxTrueExitCtls = 0x48F,
	Ia32VmxTrueEntryCtls = 0x490,
	Ia32VmxVmfunc = 0x491,

	Ia32Efer = 0xC0000080,
	Ia32Star = 0xC0000081,
	Ia32Lstar = 0xC0000082,

	Ia32Fmask = 0xC0000084,

	Ia32FsBase = 0xC0000100,
	Ia32GsBase = 0xC0000101,
	Ia32KernelGsBase = 0xC0000102,
	Ia32TscAux = 0xC0000103,
};