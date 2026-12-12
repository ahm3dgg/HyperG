#pragma once

#include "HyperG_Types.hpp"
#include "HyperG_X86Structs.hpp"

extern "C"
{
	void  __stdcall  AsmWriteGDTR(void* Gdtr);
	void  __stdcall	 AsmReadGDT(void* Gdtr);
	void  __stdcall  AsmWriteLDTR(u16 Ldtr);
	u16   __stdcall  AsmReadLDTR();
	void  __stdcall  AsmWriteIDTR(void* Idtr);
	void  __stdcall	 AsmWriteTR(u16 TaskRegister);

	void  __stdcall  AsmWriteES(u16 SegmentSelector);
	u16   __stdcall  AsmReadES();

	void  __stdcall  AsmWriteCS(u16 SegmentSelector);
	u16	  __stdcall  AsmReadCS();

	void  __stdcall  AsmWriteSS(u16 SegmentSelector);
	u16   __stdcall  AsmReadSS();
					 
	void  __stdcall  AsmWriteDS(u16 SegmentSelector);
	u16   __stdcall  AsmReadDS();
					 
	void  __stdcall  AsmWriteFS(u16 SegmentSelector);
	u16   __stdcall  AsmReadFS();
					 
	void  __stdcall  AsmWriteGS(u16 SegmentSelector);
	u16   __stdcall  AsmReadGS();

	u16   __stdcall	 AsmReadTR();
	usize __stdcall  AsmLoadAccessRightsByte(usize SegmentSelector);

	bool __stdcall	 AsmInitializeVm(void(*VmInitRoutine)(usize GuestRip, usize GuestRsp), void*);

	void __stdcall	 AsmVmmEntryPoint();

	unsigned char __stdcall AsmVmCall(u32 HypercallNumber, void* Context);

	unsigned char __stdcall AsmInvept(InvEptType InvType, PINV_EPT_DESCRIPTOR InvEptDescriptor);
};
