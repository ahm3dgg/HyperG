#pragma once

#include "Vmm.hpp"

namespace VmExitHandler
{
	bool EptViolation(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	bool Cpuid(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	bool Vmcall(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	bool ExceptionOrNmi(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	bool XSETBV(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	bool WBINVD(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
	
	bool Default(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
}