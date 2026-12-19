    .section .text.boot
    .arm
    .align 2
    .global _start
_start:
    b       _crt_main
    .space  0xBC                  @ cartridge header, filled in by tools/gbafix.py

_crt_main:
    ldr     r0, =0x04000200
    mov     r1, #0
    strh    r1, [r0, #8]          @ REG_IME = 0

    mov     r0, #0x12             @ IRQ mode
    msr     cpsr, r0
    ldr     sp, =0x03007D00       @ IRQ stack (below BIOS area)
    mov     r0, #0x1F             @ SYS mode
    msr     cpsr, r0
    ldr     sp, =0x03007C00       @ SYS stack (below IRQ stack + BIOS area)

    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
1:
    cmp     r0, r1
    strlo   r2, [r0], #4
    blo     1b

    ldr     r0, =__data_start
    ldr     r1, =__data_end
    ldr     r2, =__data_load
2:
    cmp     r0, r1
    ldrlo   r3, [r2], #4
    strlo   r3, [r0], #4
    blo     2b

    ldr     r0, =irq_handler
    ldr     r1, =0x03007FFC       @ BIOS IRQ dispatcher user handler pointer
    str     r0, [r1]

    ldr     r0, =0x04000200
    mov     r1, #0
    strh    r1, [r0]              @ REG_IE = 0
    mov     r1, #0xFF
    strh    r1, [r0, #2]          @ REG_IF = acknowledge all
    mov     r1, #1
    strh    r1, [r0]              @ REG_IE = VBlank only
    strh    r1, [r0, #8]          @ REG_IME = 1

    bl      main
3:
    b       3b

    .align 2
    .global irq_handler
irq_handler:
    push    {r0-r3, lr}
    ldr     r0, =0x04000200
    ldrh    r1, [r0, #2]          @ REG_IF
    tst     r1, #1                @ VBlank interrupt
    beq     1f
    mov     r2, #1
    strh    r2, [r0, #2]          @ acknowledge VBlank
    ldr     r2, =g_frame
    ldr     r3, [r2]
    add     r3, r3, #1
    str     r3, [r2]
1:
    pop     {r0-r3, lr}
    bx      lr

    .section .text
    .arm
    .align 2
    .global wait_vblank
wait_vblank:
    ldr     r0, =g_frame
    ldr     r1, [r0]
1:
    ldr     r2, [r0]
    cmp     r2, r1
    beq     1b
    bx      lr
