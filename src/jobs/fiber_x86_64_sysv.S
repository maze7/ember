// x86-64 System V context switch for Ember fibers.
//
// A suspended fiber is its stack pointer, which addresses the frame below. The frame must match
// SwitchFrame in fiber_posix.cpp, lowest address first:
//    0 mxcsr (32 bit)   4 x87 control word (16 bit)
//    8 r15   16 r14   24 r13   32 r12   40 rbx   48 rbp   56 return address
//
// Not compatible with CET. Shadow stacks are not switched, and a fiber resumes through an indirect
// jump to a return address. This file carries no .note.gnu.property, so the linker leaves CET off
// for any binary that includes it.

#if defined(__x86_64__)

// Both symbols are internal to the image that links Ember: not exported, and called directly.
#if defined(__APPLE__)
	#define SYM(name) _##name
	#define FUNCTION(name) .globl name; .private_extern name
	#define END(name)
#else
	#define SYM(name) name
	#define FUNCTION(name) .globl name; .hidden name; .type name, @function
	#define END(name) .size name, .-name
#endif

	.text
// void ember_fiber_switch(void** from /* rdi */, void* to /* rsi */)
	FUNCTION(SYM(ember_fiber_switch))
	.p2align 4
SYM(ember_fiber_switch):
	.cfi_startproc
	subq    $56, %rsp
	.cfi_adjust_cfa_offset 56
	stmxcsr 0(%rsp)
	fnstcw  4(%rsp)
	movq    %r15, 8(%rsp)
	movq    %r14, 16(%rsp)
	movq    %r13, 24(%rsp)
	movq    %r12, 32(%rsp)
	movq    %rbx, 40(%rsp)
	movq    %rbp, 48(%rsp)
	movq    %rsp, (%rdi)

	movq    %rsi, %rsp
	ldmxcsr 0(%rsp)
	fldcw   4(%rsp)
	movq    8(%rsp), %r15
	movq    16(%rsp), %r14
	movq    24(%rsp), %r13
	movq    32(%rsp), %r12
	movq    40(%rsp), %rbx
	movq    48(%rsp), %rbp
	movq    56(%rsp), %rax
	addq    $64, %rsp
	.cfi_adjust_cfa_offset -64
	jmpq    *%rax                 // not ret: the return predictor holds the other stack's calls
	.cfi_endproc
	END(SYM(ember_fiber_switch))

// First code a fresh fiber runs. Entered by jmp with rsp 16 byte aligned,
// r12 = entry argument, r13 = entry function. The entry never returns.
	FUNCTION(SYM(ember_fiber_trampoline))
	.p2align 4
SYM(ember_fiber_trampoline):
	.cfi_startproc
	.cfi_undefined rip
	movq    %r12, %rdi
	callq   *%r13
	ud2
	.cfi_endproc
	END(SYM(ember_fiber_trampoline))

#endif // __x86_64__

#if defined(__linux__)
	.section .note.GNU-stack,"",@progbits
#endif
