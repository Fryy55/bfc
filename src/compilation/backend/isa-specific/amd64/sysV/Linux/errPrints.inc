%ifndef ERRPRINTS_INC
%define ERRPRINTS_INC


default rel


section .rodata
	allocFailMessage1 db 0x1b,"[0;1;91m", "Error: tape memory allocation failed ", 0x1b,"[0;1;34m", "(tape size: "
	allocFailMessage1Len equ $ - allocFailMessage1
	allocFailMessage2 db ")", 0x1b,"[0;1;91m", " with code -"
	allocFailMessage2Len equ $ - allocFailMessage2
	allocFailMessage3 db 0x1b,"[0m", 0xa
	allocFailMessage3Len equ $ - allocFailMessage3

	deallocFailMessage1 db 0xa, 0x1b,"[0;1;93m", "Warn: tape memory deallocation failed ", 0x1b,"[0;1;34m", "(tape size: "
	deallocFailMessage1Len equ $ - deallocFailMessage1
	deallocFailMessage2 db ")", 0x1b,"[0;1;93m", " with code -"
	deallocFailMessage2Len equ $ - deallocFailMessage2
	deallocFailMessage3 db ". It will be garbage-collected anyway", 0x1b,"[0m", 0xa
	deallocFailMessage3Len equ $ - deallocFailMessage3

	div10Imm dq 0x199999999999999a ; ceil(2^64/10)

	extern silentFail


section .text
printNumber:
	push rbp
	mov rbp, rsp

	;* r10 - input
	; c - digit counter
	; b - char counter
	xor ecx, ecx
	xor ebx, ebx

	loopPrTS:
	;* rdx | q = r10 / 10 = r10 * M >> 64 (rdx)
	;? r10 < 2^48 - 1 < 2^64
	;? k = 48; M = ceil(2^64/10)
	mov rax, r10
	mul qword [div10Imm]

	;* rax | r = r10 - 10 * rdx
	mov rax, r10
	lea rdi, [rdx + rdx*8]
	sub rax, rdx
	sub rax, rdi

	; d - quotient
	; a - remainder (0-9)
	mov r10, rdx

	;* ecx % 3 == 0  =  ecx * M < T
	;? (3 * M) mod 2^32 = 1; M = 0xaaaaaaab
	;? T = floor(0xff'ff'ff'ff / 3) = 0x55555555
	imul edx, ecx, 0xaaaaaaab
	cmp edx, 0x55555555
	ja skipSep
	dec rsp
	mov byte [rsp], 0x27 ; `'`
	inc ebx

	skipSep:
	add eax, 0x30
	dec rsp
	mov byte [rsp], al
	inc ecx
	inc ebx

	test r10, r10
	jnz loopPrTS

	mov edi, 2
	mov rsi, rsp
	lea edx, [rbx - 1] ; 0th character adds extra `'`
	mov eax, 1 ; write
	syscall

	mov rsp, rbp
	pop rbp
	ret

allocFail:
	mov r8, rax ; mmap exit code

	mov rax, silentFail
	test eax, eax
	jnz allocFailSilent

	;* rsi - tapeSize
	mov r10, rsi

	mov edi, 2
	lea rsi, [allocFailMessage1]
	mov edx, allocFailMessage1Len
	mov eax, 1 ; write
	syscall

	call printNumber

	; edi set to stderr before syscall at the end of the call
	lea rsi, [allocFailMessage2]
	mov edx, allocFailMessage2Len
	mov eax, 1 ; write
	syscall

	mov r10, r8
	neg r10
	call printNumber

	lea rsi, [allocFailMessage3]
	mov edx, allocFailMessage3Len
	mov eax, 1 ; write
	syscall

	allocFailSilent:
	mov edi, 1
	mov eax, 60 ; exit
	syscall

deallocFail:
	mov r8, rax ; munmap exit code

	mov rax, silentFail
	test eax, eax
	jnz deallocFailSilent

	mov edi, 2
	lea rsi, [deallocFailMessage1]
	mov edx, deallocFailMessage1Len
	mov eax, 1 ; write
	syscall

	call printNumber

	lea rsi, [deallocFailMessage2]
	mov edx, deallocFailMessage2Len
	mov eax, 1 ; write
	syscall

	mov r10, r8
	neg r10
	call printNumber

	lea rsi, [deallocFailMessage3]
	mov edx, deallocFailMessage3Len
	mov eax, 1 ; write
	syscall

	deallocFailSilent:
	xor edi, edi
	mov eax, 60 ; exit
	syscall


%endif ; ERRPRINTS_INC