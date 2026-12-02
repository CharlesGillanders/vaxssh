#NO_APP
gcc2_compiled.:
___gnu_compiled_c:
.text
	.align 1
.globl _mul64
_mul64:
	.word 0x1fc
	subl2 $4,sp
	movq 4(ap),r3
	movq 12(ap),r5
	emul r3,r5,$0,r0
	movl $31,r8
	movb $1,r2
	extzv r8,r2,r3,r7
	addl2 r4,r7
	extzv r8,r2,r5,r2
	addl2 r6,r2
	mull2 r3,r2
	addl2 r2,r1
	mull2 r5,r7
	addl2 r7,r1
	ret
	.align 1
.globl _mul32x32
_mul32x32:
	.word 0x1fc
	subl2 $4,sp
	movl 4(ap),r2
	movl 8(ap),r5
	clrl r3
	clrl r6
	emul r2,r5,$0,r0
	movl $31,r8
	movb $1,r4
	extzv r8,r4,r2,r7
	addl2 r3,r7
	extzv r8,r4,r5,r4
	addl2 r6,r4
	mull2 r2,r4
	addl2 r4,r1
	mull2 r5,r7
	addl2 r7,r1
	ret
	.align 1
.globl _add64
_add64:
	.word 0x0
	subl2 $4,sp
	movq 4(ap),r0
	addl2 12(ap),r0
	adwc 16(ap),r1
	ret
	.align 1
.globl _shl64
_shl64:
	.word 0x0
	subl2 $4,sp
	ashq 12(ap),4(ap),r0
	ret
	.align 1
.globl _shr64
_shr64:
	.word 0x0
	subl2 $4,sp
	movl 12(ap),r0
	pushl r0
	movq 4(ap),-(sp)
	calls $3,___lshrdi3
	ret
	.align 1
.globl _div64
_div64:
	.word 0x0
	subl2 $4,sp
	movq 12(ap),r0
	movq r0,-(sp)
	movq 4(ap),-(sp)
	calls $4,___udivdi3
	ret
	.align 1
.globl _mod64
_mod64:
	.word 0x0
	subl2 $4,sp
	movq 12(ap),r0
	movq r0,-(sp)
	movq 4(ap),-(sp)
	calls $4,___umoddi3
	ret
