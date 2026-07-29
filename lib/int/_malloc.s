.section .bss

# nbytes to be allocated is at %rdi
.lcomm _namnt, 8
# heap has:
#	2^8 - 3 bits for the size
#	2 free bits
#	1 used flag bit
.lcomm _heap_init, 8
.lcomm _curnt_brk, 8

# amount of malloc that was done
.lcomm _nmalloc, 8

.section .text

# each chunk has:
#	if freed: size with a "free" flag and a pointer to the next
#	if allocated: size with "used" flag, the space
_malloc:
	movq %rdi, _namnt

	xorq %rcx, %rcx

	# test if it's the first malloc that's called
	cmpq $0, _heap_init
	jz _prep_first_alloc

	movq _heap_init, %rax

# find first free loop
.fff_loop:
	movq -8(%rax), %rdi
	# test every but 3 least significant bits
	# compute %rax address with counter * 8 = index of our list
	# store at %rdi and use it's address to syscall
	testq $0x7, %rdi
	jnz _prep_first_alloc

	incq %rcx
	cmpq %rcx, _nmalloc
	jl .fff_loop

_prep_first_alloc:
	# and first retrieving the curnt brk address
	xorq %rdi, %rdi
	call _brk_syscall
	# store the init address of our heap
	movq %rax, _heap_init

_prep_alloc:
	movq %rax, _curnt_brk
	movq _namnt, %rdi
	call _set_brk

_mem_alloc:
	# does whatever needed now #

# IT IS MAPPED AS FOLLOW:
# +------------------------------+
# | _namnt | | . . . . . . . . . |
# +------------------------------+
# ^________^_^pointer is here
#  ^8bytes  ^bit

	ret

_set_brk:
	# %rax has the curnt old address
	addq _namnt, %rax
	movq %rax, %rdi

	incq _nmalloc

_brk_syscall:
	# brk syscall_id
	movq $0x0c, %rax
	syscall
	ret

