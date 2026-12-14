// ARM64, Dynamite build 81 only. The builder assembles and copies just
// the listed spans into PlaybackSystem.LateUpdate. No runtime code writes.
// Slot zero corresponds to 0x14ff944. Branches use the original function's
// relative locations. The chart clock, judge, timing windows and combo
// accounting are unchanged. The caller checks the entire player hash.
.text
.p2align 2
.Lstart:
.set base, 0x14ff944
.set init_class, .Lstart + (0x1388bb8 - base)
.set position_note, .Lstart + (0x14ffa28 - base)
.set side_flag, .Lstart + (0x14ffa08 - base)
.set normal, .Lstart + (0x14ffffc - base)
.set next_note, .Lstart + (0x15006f4 - base)
.set active_auto, .Lstart + (0x1500444 - base)
.set show_auto, .Lstart + (0x15002f8 - base)

// At loop entry s0 is scroll speed, s12 is 515, s1 is 1000. Keep the side
// quotient in s2. Stack bytes 0..7 of the existing frame are free. The
// floats at offsets 8 and 12 remain in their original slots.
    fdiv s2, s12, s0
    fadd s11, s2, s1
    ldr s1, [x8, #0x3a0]
    ldr s3, [x8, #0x410]
    stp s3, s1, [sp, #8]
    fcvtzs w28, s11
    mov w8, #0x441a0000
    fmov s1, w8

// The original array access and null check stay in place. Calculate both
// travel durations once. Preserve the player's special +infinity result.
// Scroll speed cannot change inside this single-threaded render pass.
.org 0x14ff984 - base
    cbnz x25, .Lselect
    fdiv s1, s1, s0
    fmov s3, w27
    fcvtzs w10, s1
    fcvtzs w11, s2
    fcmp s1, s3
    csel w10, w19, w10, eq
    fcmp s2, s3
    csel w11, w19, w11, eq
    stp w10, w11, [sp]
    adrp x9, #(0x2f7c000 - 0x14ff000)
    ldr x9, [x9, #0xcb8]
    ldr x0, [x9]
    ldr w9, [x0, #0xe4]
    cbnz w9, .Lselect
    bl init_class
.Lselect:
    ldp w26, w10, [x22, #0x4c]
    ldp w11, w12, [sp]
    cmp w10, #0
    csel w23, w11, w12, eq
    subs w8, w26, w21
    cneg w8, w8, mi
    ldrb w9, [x22, #0x38]
    fmov s0, w27
    fcmp s11, s0
    b.eq position_note
    cmp w8, w28
    b.ge position_note
    cbnz w9, position_note
    b side_flag
    nop
    nop
    nop

// Reuse the same durations in pass two. For manual play, a non-hold
// that was inactive and a hold tail both take the original no-op path.
// Leave all handling of visible notes and hold heads in the player.
.org 0x14fff10 - base
    ldr x0, [x23]
    ldr x8, [x0, #0xb8]
    ldrb w8, [x8, #1]
    cbnz w8, .Lauto
    ldrb w9, [x22, #0x38]
    cbnz w9, next_note
    ldrh w9, [x22, #0x39]
    cbz w9, next_note
.Lauto:
    ldr w9, [x22, #0x50]
    ldp w10, w11, [sp]
    cmp w9, #0
    csel w19, w10, w11, eq
    cbz w8, normal
    b .Lstart + (0x14fff58 - base)
    nop
    nop
    nop
    nop

// In AUTO the first query of isActiveAndEnabled dominates all branches
// here. No intervening code changes the object. Reuse the answer and let
// the original code handle deactivation, showing, hits and effects.
.org 0x14fff6c - base
    cbnz w8, active_auto
.org 0x14fffa0 - base
    b.lt active_auto
.org 0x14fffd0 - base
    b.le active_auto
.org 0x15002e0 - base
    ldr w8, [x22, #0x3c]
    cbnz w8, active_auto
    b show_auto
    nop
    nop
    nop
