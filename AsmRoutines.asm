EXTERN VmmExitHandler : PROC

.CONST

VMX_OK                      EQU     0
VMX_ERROR_WITH_STATUS       EQU     1
VMX_ERROR_WITHOUT_STATUS    EQU     2

.CODE

PUSHAQ MACRO
    push    rax
    push    rcx
    push    rdx
    push    rbx
    push    -1
    push    rbp
    push    rsi
    push    rdi
    push    r8
    push    r9
    push    r10
    push    r11
    push    r12
    push    r13
    push    r14
    push    r15
ENDM

POPAQ MACRO
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     r11
    pop     r10
    pop     r9
    pop     r8
    pop     rdi
    pop     rsi
    pop     rbp
    add     rsp, 8
    pop     rbx
    pop     rdx
    pop     rcx
    pop     rax
ENDM

VMX_RETURN_STATUS MACRO
    LOCAL withStatus, withoutStatus
    jz      withStatus
    jc      withoutStatus
    mov     eax, VMX_OK
    ret
withoutStatus:
    mov     eax, VMX_ERROR_WITHOUT_STATUS
    ret
withStatus:
    mov     eax, VMX_ERROR_WITH_STATUS
    ret
ENDM

AsmWriteGDTR PROC
    lgdt    fword ptr [rcx]
    ret
AsmWriteGDTR ENDP

AsmReadGDTR PROC
    sgdt    fword ptr [rcx]
    ret
AsmReadGDTR ENDP

AsmWriteIDTR PROC
    lidt    fword ptr [rcx]
    ret
AsmWriteIDTR ENDP

AsmReadIDTR PROC
    sidt    fword ptr [rcx]
    ret
AsmReadIDTR ENDP

AsmWriteLDTR PROC
    lldt    cx
    ret
AsmWriteLDTR ENDP

AsmReadLDTR PROC
    sldt    ax
    ret
AsmReadLDTR ENDP

AsmWriteTR PROC
    ltr     cx
    ret
AsmWriteTR ENDP

AsmReadTR PROC
    str     ax
    ret
AsmReadTR ENDP

AsmWriteES PROC
    mov     es, cx
    ret
AsmWriteES ENDP

AsmReadES PROC
    mov     ax, es
    ret
AsmReadES ENDP

AsmWriteCS PROC
    mov     cs, cx
    ret
AsmWriteCS ENDP

AsmReadCS PROC
    mov     ax, cs
    ret
AsmReadCS ENDP

AsmWriteSS PROC
    mov     ss, cx
    ret
AsmWriteSS ENDP

AsmReadSS PROC
    mov     ax, ss
    ret
AsmReadSS ENDP

AsmWriteDS PROC
    mov     ds, cx
    ret
AsmWriteDS ENDP

AsmReadDS PROC
    mov     ax, ds
    ret
AsmReadDS ENDP

AsmWriteFS PROC
    mov     fs, cx
    ret
AsmWriteFS ENDP

AsmReadFS PROC
    mov     ax, fs
    ret
AsmReadFS ENDP

AsmWriteGS PROC
    mov     gs, cx
    ret
AsmWriteGS ENDP

AsmReadGS PROC
    mov     ax, gs
    ret
AsmReadGS ENDP

AsmLoadAccessRightsByte PROC
    lar     rax, rcx
    ret
AsmLoadAccessRightsByte ENDP

AsmSegmentLimit PROC
    lsl     eax, ecx
    ret
AsmSegmentLimit ENDP

AsmReadCr0 PROC
    mov     rax, cr0
    ret
AsmReadCr0 ENDP

AsmWriteCr0 PROC
    mov     cr0, rcx
    ret
AsmWriteCr0 ENDP

AsmReadCr3 PROC
    mov     rax, cr3
    ret
AsmReadCr3 ENDP

AsmWriteCr3 PROC
    mov     cr3, rcx
    ret
AsmWriteCr3 ENDP

AsmReadCr4 PROC
    mov     rax, cr4
    ret
AsmReadCr4 ENDP

AsmWriteCr4 PROC
    mov     cr4, rcx
    ret
AsmWriteCr4 ENDP

AsmXsetbv PROC
    mov     rax, rdx
    shr     rdx, 32
    xsetbv
    ret
AsmXsetbv ENDP

AsmReadDr PROC
    test    ecx, ecx
    jz      readDr0
    cmp     ecx, 1
    je      readDr1
    cmp     ecx, 2
    je      readDr2
    cmp     ecx, 3
    je      readDr3
    cmp     ecx, 6
    je      readDr6
    cmp     ecx, 7
    je      readDr7
    xor     eax, eax
    ret
 
readDr0:
    mov     rax, dr0
    ret
readDr1:
    mov     rax, dr1
    ret
readDr2:
    mov     rax, dr2
    ret
readDr3:
    mov     rax, dr3
    ret
readDr6:
    mov     rax, dr6
    ret
readDr7:
    mov     rax, dr7
    ret
AsmReadDr ENDP

AsmReadMsr PROC
    rdmsr
    shl     rdx, 32
    or      rax, rdx
    ret
AsmReadMsr ENDP

AsmWriteMsr PROC
    mov     rax, rdx
    shr     rdx, 32
    wrmsr
    ret
AsmWriteMsr ENDP

AsmReadRflags PROC
    pushfq
    pop     rax
    ret
AsmReadRflags ENDP

AsmWbinvd PROC
    wbinvd
    ret
AsmWbinvd ENDP

AsmCpuid PROC
    push    rbx
    mov     r9, rcx
    mov     eax, edx
    mov     ecx, r8d
    cpuid
    mov     dword ptr [r9 +  0], eax
    mov     dword ptr [r9 +  4], ebx
    mov     dword ptr [r9 +  8], ecx
    mov     dword ptr [r9 + 12], edx
    pop     rbx
    ret
AsmCpuid ENDP

AsmVmxOn PROC
    mov     qword ptr [rsp + 8], rcx
    vmxon   qword ptr [rsp + 8]
    VMX_RETURN_STATUS
AsmVmxOn ENDP

AsmVmxOff PROC
    vmxoff
    ret
AsmVmxOff ENDP

AsmVmPtrld PROC
    mov     qword ptr [rsp + 8], rcx
    vmptrld qword ptr [rsp + 8]
    VMX_RETURN_STATUS
AsmVmPtrld ENDP

AsmVmClear PROC
    mov     qword ptr [rsp + 8], rcx
    vmclear qword ptr [rsp + 8]
    VMX_RETURN_STATUS
AsmVmClear ENDP

AsmVmLaunch PROC
    vmlaunch
    VMX_RETURN_STATUS
AsmVmLaunch ENDP

AsmVmRead PROC
    mov     ecx, ecx
    vmread  rax, rcx
    ret
AsmVmRead ENDP

AsmVmWrite PROC
    mov     ecx, ecx
    vmwrite rcx, rdx
    ret
AsmVmWrite ENDP

AsmVmCall PROC
    vmcall
    VMX_RETURN_STATUS
AsmVmCall ENDP

AsmInvept PROC
    db      66h, 0fh, 38h, 80h, 0ah
    VMX_RETURN_STATUS
AsmInvept ENDP

AsmInitializeVm PROC
    pushfq
    PUSHAQ

    mov     rax, rcx
    mov     r8,  rdx
    mov     rcx, AsmResumeVm
    mov     rdx, rsp

    sub     rsp, 20h
    call    rax
    add     rsp, 20h

    POPAQ
    popfq
    xor     rax, rax
    ret

AsmResumeVm:
    nop
    POPAQ
    popfq

    mov     rax, 1
    ret
AsmInitializeVm ENDP

AsmVmmEntryPoint PROC
    PUSHAQ
    mov     rcx, rsp

    sub     rsp, 60h
    movaps  xmmword ptr [rsp +  0h], xmm0
    movaps  xmmword ptr [rsp + 10h], xmm1
    movaps  xmmword ptr [rsp + 20h], xmm2
    movaps  xmmword ptr [rsp + 30h], xmm3
    movaps  xmmword ptr [rsp + 40h], xmm4
    movaps  xmmword ptr [rsp + 50h], xmm5

    sub     rsp, 20h
    call    VmmExitHandler
    add     rsp, 20h

    movaps  xmm0, xmmword ptr [rsp +  0h]
    movaps  xmm1, xmmword ptr [rsp + 10h]
    movaps  xmm2, xmmword ptr [rsp + 20h]
    movaps  xmm3, xmmword ptr [rsp + 30h]
    movaps  xmm4, xmmword ptr [rsp + 40h]
    movaps  xmm5, xmmword ptr [rsp + 50h]
    add     rsp, 60h

    test    al, al
    jz      ExitVm

    POPAQ
    vmresume
    jmp     VmxError

ExitVm:
    POPAQ
    vmxoff
    jz      VmxError
    jc      VmxError

    push    rax
    popfq
    mov     rsp, rdx
    push    rcx
    ret

VmxError:
    int     3
AsmVmmEntryPoint ENDP

END