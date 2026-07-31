.section .bss

# nbytes to be allocated is at %rdi
.lcomm namnt, 8
# heap has:
#	2^8 - 3 bits for the size
#	2 free bits
#	1 used flag bit
.lcomm heap_start, 8

.section .text

.globl _imalloc

# each chunk has:
#	if freed: size with a "free" flag and a pointer to the next
#	if allocated: size with "used" flag, the space
_imalloc:
	movq %rdi, namnt
	# test if it's the first malloc that's called, heap points towards 0
	cmpq $0, heap_start
	jz .first

.first:
	# and first retrieving the curnt brk address
	xorq %rdi, %rdi
	call _brk
	# store the init address of our heap
	movq %rax, heap_start

	# clear out a whole page for us to have space
	movq $4096, %rdi
	call _brk

_mem_alloc:
	# does whatever needed now #

# IT IS MAPPED AS FOLLOW:
# +------------------------------+
# | _namnt | | . . . . . . . . . |
# +------------------------------+
# ^________^_^pointer is here
#  ^8bytes  ^bit

	jmp .
	ret

# brk syscall
_brk:
	# sys_brk
	movq $0x0c, %rax
	syscall
	ret

