EXTERN VmExitHandler : PROC

.CONST

VMX_OK                      EQU     0
VMX_ERROR_WITH_STATUS       EQU     1
VMX_ERROR_WITHOUT_STATUS    EQU     2

.CODE

; Saves all general purpose registers to the stack
PUSHAQ MACRO
    push    rax
    push    rcx
    push    rdx
    push    rbx
    push    -1      ; dummy for rsp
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

; Loads all general purpose registers from the stack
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
    add     rsp, 8    ; dummy for rsp
    pop     rbx
    pop     rdx
    pop     rcx
    pop     rax
ENDM

AsmWriteGDTR PROC
    lgdt fword ptr [rcx]
    ret
AsmWriteGDTR ENDP

AsmReadGDT PROC
    sgdt fword ptr [rcx]
    ret
AsmReadGDT ENDP

AsmWriteLDTR PROC
    lldt cx
    ret
AsmWriteLDTR ENDP

AsmWriteIDTR PROC
    lidt fword ptr [rcx]
    ret
AsmWriteIDTR ENDP

AsmReadLDTR PROC
    sldt ax
    ret
AsmReadLDTR ENDP

AsmWriteTR PROC
    ltr cx
    ret
AsmWriteTR ENDP

AsmReadTR PROC
    str ax
    ret
AsmReadTR ENDP

AsmWriteES PROC
    mov es, cx
    ret
AsmWriteES ENDP

AsmReadES PROC
    mov ax, es
    ret
AsmReadES ENDP

AsmWriteCS PROC
    mov cs, cx
    ret
AsmWriteCS ENDP

AsmReadCS PROC
    mov ax, cs
    ret
AsmReadCS ENDP

AsmWriteSS PROC
    mov ss, cx
    ret
AsmWriteSS ENDP

AsmReadSS PROC
    mov ax, ss
    ret
AsmReadSS ENDP

AsmWriteDS PROC
    mov ds, cx
    ret
AsmWriteDS ENDP

AsmReadDS PROC
    mov ax, ds
    ret
AsmReadDS ENDP

AsmWriteFS PROC
    mov fs, cx
    ret
AsmWriteFS ENDP

AsmReadFS PROC
    mov ax, fs
    ret
AsmReadFS ENDP

AsmWriteGS PROC
    mov gs, cx
    ret
AsmWriteGS ENDP

AsmReadGS PROC
    mov ax, gs
    ret
AsmReadGS ENDP

AsmLoadAccessRightsByte PROC
    lar rax, rcx
    ret
AsmLoadAccessRightsByte ENDP

; unsigned char __stdcall AsmInvept(
;     _In_ InvEptType invept_type,
;     _In_ const InvEptDescriptor *invept_descriptor);
AsmInvept PROC
    ; invept  ecx, oword ptr [rdx]
    db  66h, 0fh, 38h, 80h, 0ah
    jz errorWithCode        ; if (ZF) jmp
    jc errorWithoutCode     ; if (CF) jmp
    xor rax, rax            ; return VMX_OK
    ret

errorWithoutCode:
    mov rax, VMX_ERROR_WITHOUT_STATUS
    ret

errorWithCode:
    mov rax, VMX_ERROR_WITH_STATUS
    ret
AsmInvept ENDP

AsmInitializeVm PROC
    pushfq
    PUSHAQ
    
    mov rax, rcx
    mov r8,  rdx
    mov rcx, AsmResumeVm
    mov rdx, rsp

    sub rsp, 20h
    call rax
    add rsp, 20h

    POPAQ
    popfq
    xor rax, rax
    ret

AsmResumeVm:
    nop
    POPAQ
    popfq

    sub rsp, 8
    ; 
    add rsp, 8

    mov rax, 1
    ret
AsmInitializeVm ENDP

AsmVmmEntryPoint PROC

    PUSHAQ                  ; 0x80 bytes, RSP still 16-byte aligned (HostRsp is aligned)
    mov rcx, rsp            ; guest register context for VmmVmExitHandler

    sub rsp, 60h            ; 6 x 16 bytes for xmm0-xmm5, no extra 8
    movaps xmmword ptr [rsp +  0h], xmm0
    movaps xmmword ptr [rsp + 10h], xmm1
    movaps xmmword ptr [rsp + 20h], xmm2
    movaps xmmword ptr [rsp + 30h], xmm3
    movaps xmmword ptr [rsp + 40h], xmm4
    movaps xmmword ptr [rsp + 50h], xmm5

    sub rsp, 20h            ; shadow space; RSP is 16-aligned right before the call
    call VmExitHandler
    add rsp, 20h

    movaps xmm0, xmmword ptr [rsp +  0h]
    movaps xmm1, xmmword ptr [rsp + 10h]
    movaps xmm2, xmmword ptr [rsp + 20h]
    movaps xmm3, xmmword ptr [rsp + 30h]
    movaps xmm4, xmmword ptr [rsp + 40h]
    movaps xmm5, xmmword ptr [rsp + 50h]
    add rsp, 60h

    test al, al
    jz ExitVm

    POPAQ
    vmresume
    jmp VmxError

ExitVm:
    POPAQ
    vmxoff
    jz VmxError
    jc VmxError

    push rax
    popfq
    mov rsp, rdx
    push rcx
    ret

VmxError:
    int 3

AsmVmmEntryPoint ENDP

; unsigned char __stdcall AsmVmCall(_In_ ULONG_PTR hypercall_number,
;                                    _In_opt_ void *context);
AsmVmCall PROC
    vmcall                  ; vmcall(hypercall_number, context)
    jz errorWithCode        ; if (ZF) jmp
    jc errorWithoutCode     ; if (CF) jmp
    xor rax, rax            ; return VMX_OK
    ret

errorWithoutCode:
    mov rax, VMX_ERROR_WITHOUT_STATUS
    ret

errorWithCode:
    mov rax, VMX_ERROR_WITH_STATUS
    ret
AsmVmCall ENDP

END