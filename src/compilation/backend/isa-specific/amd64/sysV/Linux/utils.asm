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


%include "errPrints.inc"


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