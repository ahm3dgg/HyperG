#pragma once

#include "Types.hpp"
#include "IA32.hpp"

#define STDCALL __stdcall

extern "C"
{
	void  STDCALL  AsmReadGDTR(void* Gdtr);
	u16   STDCALL  AsmReadLDTR();
	u16   STDCALL  AsmReadTR();
	void  STDCALL  AsmReadIDTR(void* Idtr);

	void  STDCALL  AsmWriteGDTR(void* Gdtr);
	void  STDCALL  AsmWriteIDTR(void* Idtr);
	void  STDCALL  AsmWriteLDTR(u16 Ldtr);
	void  STDCALL  AsmWriteTR(u16 TaskRegister);

	u16   STDCALL  AsmReadCS();
	u16   STDCALL  AsmReadSS();
	u16   STDCALL  AsmReadDS();
	u16   STDCALL  AsmReadFS();
	u16   STDCALL  AsmReadGS();
	u16   STDCALL  AsmReadES();

	void  STDCALL  AsmWriteCS(u16 SegmentSelector);
	void  STDCALL  AsmWriteSS(u16 SegmentSelector);
	void  STDCALL  AsmWriteDS(u16 SegmentSelector);
	void  STDCALL  AsmWriteFS(u16 SegmentSelector);
	void  STDCALL  AsmWriteGS(u16 SegmentSelector);
	void  STDCALL  AsmWriteES(u16 SegmentSelector);

	usize STDCALL  AsmLoadAccessRightsByte(usize SegmentSelector);
	u32	  STDCALL  AsmSegmentLimit(usize SegmentSelector);

	u64   STDCALL  AsmReadCr0();
	u64   STDCALL  AsmReadCr3();
	u64   STDCALL  AsmReadCr4();

	void  STDCALL  AsmWriteCr0(u64 NewValue);
	void  STDCALL  AsmWriteCr3(u64 NewValue);
	void  STDCALL  AsmWriteCr4(u64 NewValue);

	void  STDCALL  AsmXsetbv(u32 Index, u64 Value);
	u64   STDCALL  AsmReadDr(u32 DebugRegister);

	usize STDCALL  AsmReadMsr(Msr Msr);
	void  STDCALL  AsmWriteMsr(Msr Msr, usize Value);
	usize STDCALL  AsmReadRflags();

	void  STDCALL  AsmWbinvd();
	void  STDCALL  AsmCpuid(u32* CpuInfo, u32 Function, u32 SubLeaf);

	u8    STDCALL  AsmVmxOn(usize Vmxon);
	u8    STDCALL  AsmVmxOff();
	u8    STDCALL  AsmVmPtrld(usize Vmcs);
	u8    STDCALL  AsmVmClear(usize Vmcs);
	u8    STDCALL  AsmVmLaunch();
	usize STDCALL  AsmVmRead(VmcsField Field);
	void  STDCALL  AsmVmWrite(VmcsField Field, usize Value);

	bool  STDCALL  AsmInitializeVm(void(*VmInitRoutine)(usize GuestRip, usize GuestRsp), void*);
	void  STDCALL  AsmVmmEntryPoint();

	u8    STDCALL  AsmVmCall(u32 HypercallNumber, void* Context);
	u8    STDCALL  AsmInvept(InvEptType InvType, PINV_EPT_DESCRIPTOR InvEptDescriptor);
}