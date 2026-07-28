.text
.globl _icmpPixels

# edi => 1st that's the 4-byte pxa
# esi => 2nd that's the 4-byte prev_pxa

# _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);
_icmpPixels:
	and $0xFFFFFFFF, %esi
	and $0xFFFFFFFF, %edi
	xorq %rax, %rax
	cmpl %esi, %edi
	jne .ret_diff
	movq $1, %rax
	ret

.ret_diff:
	movq $0, %rax
	ret

# ensures that this stack is not executable,
# helps prevent vulnerability and warnings..
.section .note.GNU-stack,"",@progbits
