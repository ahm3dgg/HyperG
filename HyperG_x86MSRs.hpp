#pragma once

/// See: MODEL-SPECIFIC REGISTERS (MSRS)
enum class MSR : unsigned int {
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