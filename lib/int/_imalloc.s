.section .bss
	# nbytes to be allocated is at %rdi
	# %rdi does NOT act as offset: it should be the target address
	# but, when set to 0 (non reachable), then it returns the current one
.lcomm namnt, 8

# heap has:
#	2^8 - 3 bits for the size
#	2 free bits
#	1 used flag bit

.globl heap_start
.lcomm heap_start, 8 # initial brk address

.lcomm curnt_block, 8 # current_block_alloc
.lcomm last_block, 8 # last allocated block

.section .text

.globl _imalloc

# each chunk has:
# freed: size with a "free" flag and a pointer to the next
# allocated: size with "used" flag, the space

_imalloc:
	movq %rdi, namnt(%rip)
	
	# .bss starts it as null
	cmpq $0, heap_start(%rip)
	jnz heap_alloc

.f1:
	xor %rdi, %rdi
	call brk_syscall

	# this is to prepare beforehand:
	# and what, indeed, have to be prepared:
	#	get brk address, pass it over to heap_start
	#	8 bytes above will store the alloc' size
	movq %rax, heap_start(%rip)
	movq %rax, curnt_block(%rip)

heap_alloc:
	movq curnt_block(%rip), %rbx
	movq %rbx, last_block(%rip)

	# new brk == last_block + 8 + namnt
	movq %rbx, %rdi
	# already reserving space up there probably
	addq $8, %rdi # reserve space for saving namnt
	addq namnt(%rip), %rdi

	call brk_syscall

	movq %rax, curnt_block(%rip)

	# %rax stores the curnt_block's address -> the start of it
	# moving the amount there
	movq namnt(%rip), %rax
	# but, as bytes, the three 0x..000 least significant bits are garbagae
	# we can just turn them all off, except for the last one, since we're using it
	andq $~0x6, %rax
	# orb $0x1, %al
	movq %rax, (%rbx)

	leaq 8(%rbx), %rax
	ret

brk_syscall:
	xorq %rax, %rax
	movb $0x0c, %al
	syscall
	ret
