# x86-64 hot loops for ansui, System V AMD64 calling convention.
# A pixel is exactly 4 bytes, so every loop below works on 32-bit words.
# The high byte of a pixel word is the `redraw` bookkeeping flag and is
# masked out of every visible comparison.

	.text

# uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2)
#   edi = px1, esi = px2 (4-byte structs pass in integer registers)
	.globl	_icmpPixels
	.type	_icmpPixels, @function
_icmpPixels:
	movl	%edi, %eax
	xorl	%esi, %eax
	andl	$0x00ffffff, %eax
	sete	%al
	movzbl	%al, %eax
	ret
	.size	_icmpPixels, .-_icmpPixels

# void _ifillPixels(ANSUI_PIXEL *dst, uint32_t pixel, size_t count)
#   rdi = dst, esi = pixel, rdx = count
	.globl	_ifillPixels
	.type	_ifillPixels, @function
_ifillPixels:
	movl	%esi, %eax
	movq	%rdx, %rcx
	rep stosl
	ret
	.size	_ifillPixels, .-_ifillPixels

# void _icopyPixels(ANSUI_PIXEL *dst, const ANSUI_PIXEL *src, size_t count)
#   rdi = dst, rsi = src, rdx = count (regions must not overlap)
	.globl	_icopyPixels
	.type	_icopyPixels, @function
_icopyPixels:
	movq	%rdx, %rcx
	rep movsl
	ret
	.size	_icopyPixels, .-_icopyPixels

# size_t _icountChangedPixels(const ANSUI_PIXEL *cur,
#                             const ANSUI_PIXEL *prev, size_t count)
#   rdi = cur, rsi = prev, rdx = count
# SSE2 processes 4 pixels per iteration; a scalar tail handles the rest.
	.globl	_icountChangedPixels
	.type	_icountChangedPixels, @function
_icountChangedPixels:
	xorl	%eax, %eax		# changed = 0
	xorl	%ecx, %ecx		# i = 0
	movdqa	.Lpixel_mask(%rip), %xmm2
	leaq	.Lpopcount4(%rip), %r8

	cmpq	$4, %rdx
	jb	.Lcount_tail
.Lcount_loop4:
	movdqu	(%rdi,%rcx,4), %xmm0
	movdqu	(%rsi,%rcx,4), %xmm1
	pand	%xmm2, %xmm0
	pand	%xmm2, %xmm1
	pcmpeqd	%xmm1, %xmm0		# 0xffffffff where equal
	movmskps %xmm0, %r9d		# one bit per pixel
	xorl	$0xf, %r9d		# bits of *changed* pixels
	movzbl	(%r8,%r9), %r9d
	addq	%r9, %rax
	addq	$4, %rcx
	movq	%rdx, %r9
	subq	%rcx, %r9
	cmpq	$4, %r9
	jae	.Lcount_loop4

.Lcount_tail:
	cmpq	%rdx, %rcx
	jae	.Lcount_done
	movl	(%rdi,%rcx,4), %r9d
	xorl	(%rsi,%rcx,4), %r9d
	andl	$0x00ffffff, %r9d
	setne	%r9b
	movzbl	%r9b, %r9d
	addq	%r9, %rax
	incq	%rcx
	jmp	.Lcount_tail
.Lcount_done:
	ret
	.size	_icountChangedPixels, .-_icountChangedPixels

	.section .rodata
	.p2align 4
.Lpixel_mask:
	.long	0x00ffffff, 0x00ffffff, 0x00ffffff, 0x00ffffff
.Lpopcount4:
	.byte	0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4

# Non-executable stack.
	.section .note.GNU-stack,"",@progbits
