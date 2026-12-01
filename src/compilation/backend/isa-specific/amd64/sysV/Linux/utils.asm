;! runtime register scheme
;
;* rbx - scratch register
;? rax, rcx, r11 - syscall unusable (syscall #, ret, clobbers)
;? rsp, rbp - used conventionally (unusable as GPRs)
;* rax - shift call argument
;
;  rdi, rdx - 1 (fd and size for read/write syscalls)
;* rsi - current tape pointer
;* r8 - min/starting tape address; included
;* r9 - max/ending tape address; excluded
;  r10 - tapeSize
;
;* r12 - read fptr
;* r13 - write fptr
;* r14 - shiftLeft fptr
;* r15 - shiftRight fptr
default rel


extern tapeSize
extern silentFail


section .rodata
	allocFailMessage1 db 0x1b,"[0;1;91m", "Error: tape memory allocation failed ", 0x1b,"[0;1;34m", "(tape size: "
	allocFailMessage1Len equ $ - allocFailMessage1
	allocFailMessage2 db ")", 0x1b,"[0m", 0xa
	allocFailMessage2Len equ $ - allocFailMessage2

	deallocFailMessage1 db 0xa, 0x1b,"[0;1;93m", "Warn: tape memory deallocation failed ", 0x1b,"[0;1;34m", "(tape size: "
	deallocFailMessage1Len equ $ - deallocFailMessage1
	deallocFailMessage2 db ")", 0x1b,"[0;1;93m", ". It will be garbage-collected anyway", 0x1b,"[0m", 0xa
	deallocFailMessage2Len equ $ - deallocFailMessage2

	div10Imm dq 0x199999999999999a ; ceil(2^64/10)


section .text
	global _start

	extern main

read:
	xor eax, eax ; read
	syscall
	ret

write:
	mov eax, 1 ; write
	syscall
	ret

shiftLeft:
	sub rsi, rax

	loopShL:
	cmp r8, rsi
	jbe contShL

	add rsi, r10
	jmp loopShL
	contShL:

	ret

shiftRight:
	add rsi, rax

	loopShR:
	cmp rsi, r9
	jb contShR

	sub rsi, r10
	jmp loopShR
	contShR:

	ret


printTapeSize:
	push rbp
	mov rbp, rsp

	; c - digit counter
	; b - char counter
	xor ecx, ecx
	xor ebx, ebx

	loopPrTS:
	;* rax | q = r10 / 10 = r10 * M >> 64 (rax)
	;? r10 < 2^48 - 1 < 2^64
	;? k = 48; M = ceil(2^64/10)
	mov rax, r10
	mul qword [div10Imm]

	;* rdx | r = r10 - 10 * rax
	lea r8, [rax + rax*8]
	lea rdx, [r10 - rax]
	sub rdx, r8

	; a - quotient
	; d - remainder (0-9)
	mov r10, rax

	add edx, 0x30
	dec rsp
	mov byte [rsp], dl

	;* ecx % 3 == 0  =  ecx * M < T
	;? (3 * M) mod 2^32 = 1; M = 0xaaaaaaab
	;? T = floor(0xff'ff'ff'ff / 3) = 0x55555555
	imul eax, ecx, 0xaaaaaaab
	cmp eax, 0x55555555
	ja skipSep
	dec rsp
	mov byte [rsp], 0x27 ; `'`
	inc ebx

	skipSep:
	inc ecx
	inc ebx
	test r10, r10
	jnz loopPrTS

	mov edi, 1
	mov rsi, rsp
	lea edx, [ebx - 1] ; 0th character adds extra `'`
	mov eax, 1 ; write
	syscall

	mov rsp, rbp
	pop rbp
	ret

allocFail:
	mov rax, silentFail
	test eax, eax
	jnz allocFailSilent

	mov edi, 1
	lea rsi, [allocFailMessage1]
	mov edx, allocFailMessage1Len
	mov eax, 1 ; write
	syscall

	call printTapeSize

	; edi set to stdout before syscall at the end of the call
	lea rsi, [allocFailMessage2]
	mov edx, allocFailMessage2Len
	mov eax, 1 ; write
	syscall

	allocFailSilent:
	mov edi, 1
	mov eax, 60 ; exit
	syscall

deallocFail:
	mov rax, silentFail
	test eax, eax
	jnz deallocFailSilent

	mov edi, 1
	lea rsi, [deallocFailMessage1]
	mov edx, deallocFailMessage1Len
	mov eax, 1 ; write
	syscall

	call printTapeSize

	lea rsi, [deallocFailMessage2]
	mov edx, deallocFailMessage2Len
	mov eax, 1 ; write
	syscall

	deallocFailSilent:
	xor edi, edi
	mov eax, 60 ; exit
	syscall


_start:
	xor edi, edi ; addr
	mov rsi, tapeSize ; length
	mov edx, 0x3 ; prot (PROT_READ | PROT_WRITE; 0b01 | 0b10)
	mov r10d, 0x22 ; flags (MAP_ANONYMOUS | MAP_PRIVATE; 0x20 | 0x02)
	mov r8, -1 ; fd
	xor r9d, r9d ; offset
	mov eax, 9 ; mmap
	syscall

	test rax, rax
	js allocFail

	; register setup
	mov edi, 1
	mov edx, 1
	mov r10, rsi ; tapeSize
	mov r8, rax ; tape begin addr
	lea r9, [rax + r10] ; tape end addr
	shr rsi, 1
	lea rsi, [rax + rsi] ; cur tape pointer (midway)
	lea r12, [read]
	lea r13, [write]
	lea r14, [shiftLeft]
	lea r15, [shiftRight]

	call main

	; cleanup
	mov rdi, r8
	mov rsi, r10
	mov eax, 11 ; munmap
	syscall

	test rax, rax
	jnz deallocFail

	xor edi, edi
	mov eax, 60 ; exit
	syscall