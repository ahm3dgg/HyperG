#pragma once

#include "Vmm.hpp"

namespace VmExitHandler
{
	bool EptViolation(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
	bool Cpuid(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
	bool Vmcall(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
	bool ExceptionOrNmi(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
	bool XSETBV(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
	bool INVD(PVCPU Vcpu, PGUEST_CONTEXT GuestContext);
}