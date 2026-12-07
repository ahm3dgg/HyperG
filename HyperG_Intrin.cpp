#include "HyperG_Intrin.hpp"
#include <intrin.h>

VOID
VmWrite(VmcsField Field, usize Value)
{
	__vmx_vmwrite(static_cast<usize>(Field), Value);
}

usize VmRead(VmcsField Field)
{
	usize value = 0;
	__vmx_vmread(static_cast<usize>(Field), &value);
	return value;
}

u8 VmxOn(usize Vmxon)
{
	return __vmx_on(&Vmxon);
}

u8 VmLaunch()
{
	return __vmx_vmlaunch();
}

u8 VmPtrld(usize Vmcs)
{
	return __vmx_vmptrld(&Vmcs);
}

u8 VmClear(usize Vmcs)
{
	return __vmx_vmclear(&Vmcs);
}

VOID VmxOff()
{
	__vmx_off();
}

u64 ReadCr0()
{
	return __readcr0();
}

u64 ReadCr4()
{
	return __readcr4();
}

u64 ReadCr3()
{
	return __readcr3();
}

VOID WriteCr0(u64 NewValue)
{
	__writecr0(NewValue);
}

VOID WriteCr4(u64 NewValue)
{
	__writecr4(NewValue);
}

VOID WriteCr3(u64 NewValue)
{
	__writecr3(NewValue);
}

usize ReadMsr(MSR Msr)
{
	return __readmsr(static_cast<unsigned long>(Msr));
}

usize ReadRflags()
{
	return __readeflags();
}

usize SegmentLimit(usize SegmentSelector)
{
	return __segmentlimit(SegmentSelector);
}

VOID WriteMsr(MSR Msr, usize Value)
{
	__writemsr(static_cast<unsigned long>(Msr), Value);
}
