default rel


section .rodata
	asciiHeader db 0xa, "ASCII  | "
	asciiHeaderLen equ $ - asciiHeader
	hexHeader db "Hex    | "
	headerLen equ $ - hexHeader
	uDecHeader db "UDec   | "
	sDecHeader db "SDec   | "
	ptrHeader db "CurPtr | "

	div10Imm32 dq 0x1999999a ; ceil(2^32/10)


section .text
	extern shiftLeft
	extern shiftRight

	global hashtag

; ASCII  |                   B    :
; Hex    |   0b   00   7f   42   3a   80   82
; UDec   |   11    0  127   66   58  128  130
; SDec   |   11    0  127   66   58 -128 -126
;        |
; CurPtr |                   ^
;            [     5    ]   [1]  [    5     ]
hashtag:
	;* free registers:
	;*   rax, rcx, r11 (syscall clobbers)
	;*   rsi (stack saved; -8)
	;*   r12 (stack saved: -128)
	;*   rdi, rdx (restore to 1 before ret)
	; leaf subroutine; red zone until rbp - 128 inclusive
	; prologue/epilogue to not pay naked rsp-rel mod00/01/10 sib encoding tax
	;
	;* main doesn't touch the stack, so alignment (rsp factor at a given time) is:
	;* _start         16
	;*   main         8
	;*     hashtag    16
	;*     ^ rbp is 16 bytes aligned

	; useless rbp on entry
	mov rbp, rsp

	;? stack
	;?
	;? retaddr   | 0 - 8   <-- rbp; rsp
	;? saved rsi | -8 - -1
	;? addr0     | -16 - -9   keeping alignment 8 bytes
	;? addr1     | -24 - -17
	;? addr2     | -32 - -25
	;? ...
	;? addr5     | -56 - -49
	;? ...
	;? addr10    | -96 - -89
	;? val0      | -97
	;? val1      | -98
	;? val2      | -99
	;? ...
	;? val5      | -102
	;? ...
	;? val10     | -107
	;? "xxxX "   | -112 - -108   4 bytes alignment
	;? newline   | -113
	;? sign byte | -114
	;?
	;? saved r12 | -128 - -120
	;
	;! addr formula   qword [rbp + ind*8 + -104]         ind decreasing in [11;0)
	;! val formula    byte [rbp + ind + -108]            ind decreasing in [11;0)
	;! buffer vars    -112, -111, -110, {-109}, [-108]   byte [rbp + ind + -109], ind = current digit count negated
	mov qword [rbp - 128], r12 ; read fptr
	mov qword r12, rsi ; current ptr; saved temporarily for calls


	mov eax, 5
	call shiftLeft

	mov eax, 1
	mov ecx, 11
	.fillLoop:
	mov qword [rbp + rcx*8 + -104], rsi
	movzx edx, byte [rsi]
	mov byte [rbp + rcx + -108], dl

	call shiftRight
	dec ecx
	test ecx, ecx
	jnz .fillLoop


	mov qword [rbp - 8], r12 ; save cur ptr

	mov dword [rbp - 112], 0x20202020 ; LE 20 20 20 20
	mov byte [rbp - 108], 0x20
	mov byte [rbp - 113], 0x0a



	;* ascii row
	mov edi, 2
	lea rsi, [asciiHeader]
	mov edx, asciiHeaderLen
	mov eax, 1 ; write
	syscall


	mov r12d, 11
	lea rsi, [rbp - 112]
	.printASCII:
	movzx edx, byte [rbp + r12 + -108]
	sub edx, 0x20 ; [0x20;0x7e] -> [0x00;0x5e] => al = (dl < 5f) ? dl : 20
	xor eax, eax

	cmp dl, 0x5f
	cmovb eax, edx
	add eax, 0x20

	mov byte [rbp - 109], al

	; edi, rsi set already
	mov edx, 5
	mov eax, 1 ; write
	syscall

	dec r12
	test r12, r12
	jnz .printASCII


	dec rsi ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall



	;* hex row
	lea rsi, [hexHeader]
	mov edx, headerLen
	mov eax, 1 ; write
	syscall


	mov r12d, 11
	lea rsi, [rbp - 112]
	.printHex:
	movzx edx, byte [rbp + r12 + -108]
	mov eax, edx

	; d:a
	shr edx, 4
	and eax, 0xf

	; cl = dl < 0xa ? dl : dl + 0x61 - 0x30 - 0xa (0x27)
	lea ecx, [rdx + 0x27]
	cmp edx, 0xa
	cmovb ecx, edx
	add ecx, 0x30

	mov byte [rbp - 110], cl

	; cl = al < 0xa ? al : al + 0x27
	lea ecx, [rax + 0x27]
	cmp eax, 0xa
	cmovb ecx, eax
	add ecx, 0x30

	mov byte [rbp - 109], cl

	mov edx, 5
	mov eax, 1 ; write
	syscall

	dec r12
	test r12, r12
	jnz .printHex


	dec rsi ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall



	;* udec row
	lea rsi, [uDecHeader]
	mov edx, headerLen
	mov eax, 1 ; write
	syscall


	mov r12d, 11
	lea rsi, [rbp - 112]
	.printUDec:


	mov dword [rbp - 112], 0x20202020 ; erase old digits

	; rcx - digit counter (negated)
	; edx - current val
	; esi - old value (during remainder calculation)
	; eax - scratch
	xor ecx, ecx
	movzx edx, byte [rbp + r12 + -108]
	.convUDec:
	; edx | q = edx / 10 = edx * M >> 32 (edx)
	;? edx < 2^8 < 2^32
	;? k = 32; M = ceil(2^32/10)
	mov eax, edx
	mov esi, edx
	mul dword [div10Imm32]

	; dec buf [ind] | r + 0x30 = esi - 10 * edx + 0x30
	lea eax, [rdx + rdx*4 - 0x18]
	shl eax, 1
	sub esi, eax
	; esi - (2 * eax) = esi - 2 * edx - 8 * edx + 2 * 0x18 = esi - 10 * edx + 0x30
	mov byte [rbp + rcx + -109], sil

	dec rcx
	test edx, edx
	jnz .convUDec


	lea rsi, [rbp - 112]
	mov edx, 5
	mov eax, 1 ; write
	syscall

	dec r12
	test r12, r12
	jnz .printUDec


	dec rsi ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall



	;* sdec row
	lea rsi, [sDecHeader]
	mov edx, headerLen
	mov eax, 1 ; write
	syscall


	mov r12d, 11
	.printSDec:


	mov dword [rbp - 112], 0x20202020 ; erase old digits

	; rcx - digit counter (negated)
	; edx - current val
	; esi - old value (during remainder calculation)
	; eax - scratch
	xor ecx, ecx
	movzx edx, byte [rbp + r12 + -108]

	; sign correction
	mov eax, 0x20
	mov esi, '-'
	test dl, 0b1000_0000
	cmovnz eax, esi
	mov byte [rbp - 114], al
	jz .convSDec
	neg edx
	and edx, 0xff

	.convSDec:
	; edx | q = edx / 10 = edx * M >> 32 (rdx)
	;? edx < 2^8 < 2^32
	;? k = 32; M = ceil(2^32/10)
	mov eax, edx
	mov esi, edx
	mul dword [div10Imm32]

	; dec buf [ind] | r + 0x30 = esi - 10 * edx + 0x30
	lea eax, [rdx + rdx*4 - 0x18]
	shl eax, 1
	sub esi, eax
	; esi - (2 * eax) = esi - 2 * edx - 8 * edx + 2 * 0x18 = esi - 10 * edx + 0x30
	mov byte [rbp + rcx + -109], sil

	dec rcx
	test edx, edx
	jnz .convSDec


	; sign at -114
	movzx edx, byte [rbp - 114]
	mov byte [rbp + rcx + -109], dl


	lea rsi, [rbp - 112]
	mov edx, 5
	mov eax, 1 ; write
	syscall

	dec r12
	test r12, r12
	jnz .printSDec


	dec rsi ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall



	;* ptr row
	mov dword [rbp - 112], 0x20202020

	; 8 bytes of blank header
	inc rsi ; lea rsi, [rbp - 112]
	mov edx, 5
	mov eax, 1 ; write
	syscall

	inc rsi ; lea rsi, [rbp - 111]
	mov byte [rbp - 109], '|' ; will be overwritten
	dec edx ; mov edx, 4
	mov eax, 1 ; write
	syscall

	sub rsi, 2 ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall


	lea rsi, [ptrHeader]
	mov edx, headerLen
	mov eax, 1
	syscall


	mov r12d, 11
	lea rsi, [rbp - 112]
	mov edx, 5
	.printPtr:
	mov rcx, qword [rbp - 8] ; cur ptr

	mov r11d, 0xc2 ; '^' = 0x5e; (0xc2 + 0x5e) mod 2^8 = 0x20
	sub rcx, qword [rbp + r12*8 + -104]
	cmovnz ecx, r11d
	add ecx, 0x5e

	mov byte [rbp - 109], cl

	mov eax, 1 ; write
	syscall

	dec r12
	test r12, r12
	jnz .printPtr


	dec rsi ; lea rsi, [rbp - 113]
	mov edx, 1
	mov eax, 1 ; write
	syscall



	;* cleanup
	mov edi, 1
	mov edx, 1
	mov rsi, qword [rbp - 8]
	mov r12, qword [rbp - 128]
	ret