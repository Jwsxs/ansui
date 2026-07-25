#   around the 5th test:
#   Size: 3 bytes, 1 byte alignment
#   27.94% on C 3 whole comparisons
#   5.52% on ASM 1 simpl comparison

#   around the 10th test:
#   Size: 3 bytes, 1 byte alignment
#   47.64% on C 3 whole comparisons
#   5.64% on ASM 1 simpl comparison

#   Free'd up to 22.5% of total exe
#   time for other kernel work.

#   GodBolt.org generates the scrip
#   as cmp %esi, %edi, and then and
#   edi with 2^12, later on sete ax
#   for return...

#   could be really faster, but ill
#   stick with what i have for now.

.text
.globl _icmpPixels
.globl _icmpPositions

# edi => 1st that's the 4-byte pxa
# esi => 2nd that's the 4-byte prev_pxa
_icmpPixels:
    and $0xFFFFFFFF, %esi
    and $0xFFFFFFFF, %edi
    xor %rax, %rax

_icmpPositions:
    cmp %esi, %edi
    jne .ret_diff
    mov $1, %rax
    ret

.ret_diff:
    mov $0, %rax
    ret

# ensures that this stack is not executable,
# helps prevent vulnerability and warnings..
.section .note.GNU-stack,"",@progbits
