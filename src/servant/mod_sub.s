# SPDX-License-Identifier: AGPL-3.0-or-later
# SOTN Ultimate add-on (step 15): the familiars' subtitles, hand-written
# (included by mod_sub.h; GCC's code for these was ~1 KB too big for the
# Faerie's slot). The layouts it uses are checked by mod_sub.h's
# MS_CHECKs. .set reorder: as fills the branch / load delay slots.
# 2026-12-07: each glyph is its own 8x8 sprite read straight from the
# resident font page (tpage 0x1E, VRAM 0x380, 0x100: the 8x8 font, and
# under Retrans the patch's 8 px font in its tiles 0x60..); nothing is
# written to VRAM (the old text bands at VRAM 2, 0x180 were stage and boss
# graphics in places: the Outer Wall's elevator, the Saturn Maria fight).
    .pushsection .text
    .set push
    .set mips1
    .set reorder
    .set at

# ModPlaySfx(id): every sound a familiar plays. A line with a subtitle:
# an XA line (id < 0x600) hooks the sound event entity playing it
# (g_CurrentEntity); a call-out gets a subtitle entity in a free event
# slot (g_Entities[5..7], params 0xFFFF). Both get 61 primitives (the
# band, then 60 glyph sprites) and ModSubUpdate; the line becomes
# g_ModSub's.
    .align 2
    .globl ModPlaySfx
    .ent ModPlaySfx
ModPlaySfx:
    addiu   $sp, $sp, -32
    sw      $ra, 28($sp)
    sw      $s2, 24($sp)
    sw      $s1, 20($sp)
    sw      $s0, 16($sp)
    move    $s0, $a0
    li      $t9, 0x8003C7DC         # g_api.PlaySfx
    lw      $t9, 0($t9)
    jalr    $t9                     # (a0 = id)
    jal     ModSubLang
    bltz    $v0, mps_ret            # Subtitles off
    move    $s2, $v0                # the Dub
    la      $s1, g_ModSubLines
    la      $t3, g_ModSubLinesEnd
    lw      $t3, 0($t3)
    addu    $t3, $s1, $t3           # the table's end
mps_find:
    lh      $t4, 0($s1)
    beq     $t4, $s0, mps_found
    addiu   $s1, $s1, 18
    bne     $s1, $t3, mps_find
    b       mps_ret
mps_found:
    sll     $t5, $s2, 2
    addu    $t5, $t5, $s2           # dub * 5
    addu    $t5, $s1, $t5
    lbu     $t5, 2($t5)             # dub[d].str
    li      $t6, 0xFF
    beq     $t5, $t6, mps_ret       # no subtitle for this dub
    slti    $t0, $s0, 0x600
.ifdef MOD_SUB_NOCALL
    beqz    $t0, mps_ret            # call-outs: none in this familiar
.else
    beqz    $t0, mps_call
.endif
    la      $t1, g_CurrentEntity    # XA: the sound event entity
    lw      $s2, 0($t1)
    b       mps_prims
.ifndef MOD_SUB_NOCALL
mps_call:
    la      $s2, g_Entities + 5 * 0xBC
    la      $t2, g_Entities + 8 * 0xBC
mps_slot:
    lhu     $t3, 0x26($s2)          # entityId
    beqz    $t3, mps_free
    addiu   $s2, $s2, 0xBC
    bne     $s2, $t2, mps_slot
    b       mps_ret                 # no free slot
mps_free:
    move    $a0, $s2
    jal     ModSubKill
    li      $t0, 0xDE               # a familiar id (pfnUpdate is ours)
    sh      $t0, 0x26($s2)
    li      $t0, 1
    sh      $t0, 0x2C($s2)          # step 1: DRA leaves pfnUpdate alone
    li      $t0, 0xFFFF
    sh      $t0, 0x30($s2)          # params: a call-out
    li      $t0, 0x04000000         # FLAG_KEEP_ALIVE_OFFCAMERA
    sw      $t0, 0x34($s2)
.endif
mps_prims:
    lw      $t0, 0x34($s2)
    li      $t1, 0x800000           # FLAG_HAS_PRIMS
    and     $t2, $t0, $t1
    bnez    $t2, mps_hook
    li      $a0, 6                  # PRIM_SPRT
    li      $a1, 61                 # the band + 60 glyphs (2 lines of 30)
    li      $t9, 0x8003C7B8         # g_api.AllocPrimitives
    lw      $t9, 0($t9)
    jalr    $t9
    sll     $v0, $v0, 16
    sra     $v0, $v0, 16
    bltz    $v0, mps_nomem
    sw      $v0, 0x64($s2)          # primIndex
    lw      $t0, 0x34($s2)
    li      $t1, 0x800000
    or      $t0, $t0, $t1
    sw      $t0, 0x34($s2)
    sll     $t1, $v0, 5             # * 0x34
    sll     $t2, $v0, 4
    addu    $t1, $t1, $t2
    sll     $t2, $v0, 2
    addu    $t1, $t1, $t2
    la      $t0, g_PrimBuf
    addu    $t0, $t0, $t1
    li      $t5, 0x03000000         # the band: r0 g0 b0 0, type PRIM_G4
    sw      $t5, 4($t0)             # (popup.h's)
    sw      $zero, 0x10($t0)        # r1 g1 b1 0
    li      $t5, 0x005F5F5F         # r2 / r3 ... gray
    sw      $t5, 0x1C($t0)
    sw      $t5, 0x28($t0)
    sh      $zero, 0x1A($t0)        # tpage 0: 50/50
    li      $t5, 0x1FD
    sh      $t5, 0x26($t0)
    li      $t5, 8                  # DRAW_HIDE
    sh      $t5, 0x32($t0)
    lw      $t0, 0($t0)
mps_sprt:                           # the glyphs: 8x8 sprites of the font page
    li      $t5, 8
    sb      $t5, 0x18($t0)          # w
    sb      $t5, 0x19($t0)          # h
    sh      $t5, 0x32($t0)          # DRAW_HIDE
    li      $t5, 0x1E               # tpage: the font page (VRAM 0x380, 0x100)
    sh      $t5, 0x1A($t0)
    li      $t5, 0x1A1              # PAL_UNK_1A1: the cutscene text's
    sh      $t5, 0xE($t0)
    li      $t5, 0x1FE
    sh      $t5, 0x26($t0)          # priority
    lw      $t0, 0($t0)             # next
    bnez    $t0, mps_sprt
    b       mps_hook
mps_nomem:
.ifndef MOD_SUB_NOCALL
    slti    $t0, $s0, 0x600
    bnez    $t0, mps_ret
    move    $a0, $s2                # the call-out's entity goes
    jal     ModSubKill
.endif
    b       mps_ret
mps_hook:
    la      $t0, ModSubUpdate
    slti    $t1, $s0, 0x600
    beqz    $t1, mps_set
    lw      $t2, 0x28($s2)          # XA: keep the sound event's update
    beq     $t2, $t0, mps_set
    la      $t3, g_ModSub
    sw      $t2, 8($t3)             # xaOrig
mps_set:
    sw      $t0, 0x28($s2)          # pfnUpdate
    la      $t3, g_ModSub
    sw      $s2, 0($t3)             # owner
    sw      $s1, 4($t3)             # line
    sw      $zero, 12($t3)          # t = key = 0
mps_ret:
    lw      $ra, 28($sp)
    lw      $s2, 24($sp)
    lw      $s1, 20($sp)
    lw      $s0, 16($sp)
    addiu   $sp, $sp, 32
    jr      $ra
    .end ModPlaySfx

# ModSubShow(e, show): the subtitle's primitives (the entity's: the band,
# then the glyphs). Not the owner: all hidden. Else the box due at
# g_ModSub.t; when the box, Dub or font changed (g_ModSub.key) the glyphs
# are laid out again, centred, the band (popup.h's, gray) under them.
    .align 2
    .globl ModSubShow
    .ent ModSubShow
ModSubShow:
    addiu   $sp, $sp, -40
    sw      $ra, 36($sp)
    sw      $s3, 32($sp)
    sw      $s2, 28($sp)
    sw      $s1, 24($sp)
    sw      $s0, 20($sp)
    lw      $t0, 0x34($a0)          # flags
    li      $t1, 0x800000           # FLAG_HAS_PRIMS
    and     $t0, $t0, $t1
    beqz    $t0, mss_ret
    move    $s0, $a0
    move    $s3, $a1                # show
    lw      $t0, 0x64($a0)          # primIndex
    sll     $t1, $t0, 5             # * 0x34
    sll     $t2, $t0, 4
    addu    $t1, $t1, $t2
    sll     $t2, $t0, 2
    addu    $t1, $t1, $t2
    la      $s1, g_PrimBuf
    addu    $s1, $s1, $t1           # the band
    move    $s2, $zero              # key (0: hidden)
    la      $t0, g_ModSub
    lw      $t1, 0($t0)
    bne     $t1, $s0, mss_hide      # not the owner (g_ModSub.key is the owner's)
    beqz    $s3, mss_new
    jal     ModSubLang
    bltz    $v0, mss_new            # Subtitles off
    la      $t0, g_ModSub
    lw      $t1, 4($t0)             # line
    sll     $t2, $v0, 2
    addu    $t2, $t2, $v0           # dub * 5
    addu    $t1, $t1, $t2
    addiu   $t1, $t1, 2             # d
    lbu     $t3, 0($t1)             # d->str
    li      $t4, 0xFF
    beq     $t3, $t4, mss_new
    lh      $t5, 12($t0)            # t
    move    $t6, $zero              # box
mss_box:
    sltiu   $t7, $t6, 3
    beqz    $t7, mss_key
    addu    $t7, $t1, $t6
    lbu     $t7, 2($t7)             # d->at[box]
    beqz    $t7, mss_key
    sll     $t7, $t7, 2             # 4-frame units
    slt     $t8, $t5, $t7
    bnez    $t8, mss_key
    addiu   $t6, $t6, 1
    b       mss_box
mss_key:
    sll     $t7, $v0, 2
    or      $s2, $t6, $t7           # box | dub << 2
    ori     $s2, $s2, 0x20
    la      $t7, g_ModSubTextPack   # &g_ModDub.textPack (mod_sub.h)
    lw      $t7, 0($t7)
    lbu     $t7, 0($t7)
    li      $t8, 2                  # MOD_TEXT_PACK_RT
    bne     $t7, $t8, mss_new
    ori     $s2, $s2, 0x10          # | Retrans << 4
mss_new:
    la      $t0, g_ModSub
    lh      $t7, 14($t0)            # key
    beq     $t7, $s2, mss_ret       # as laid out
    sh      $s2, 14($t0)
mss_hide:
    move    $t0, $s1                # all hidden (the band too)
    li      $t5, 8                  # DRAW_HIDE
mss_h:
    sh      $t5, 0x32($t0)
    lw      $t0, 0($t0)
    bnez    $t0, mss_h
    beqz    $s2, mss_ret
    la      $t7, g_ModSubStr
    sll     $t3, $t3, 2
    addu    $t7, $t7, $t3
    lw      $s3, 0($t7)             # s
    andi    $t6, $s2, 3             # boxes to skip (\f)
mss_skip:
    beqz    $t6, mss_draw
    lbu     $t7, 0($s3)
    addiu   $s3, $s3, 1
    bne     $t7, 12, mss_skip
    addiu   $t6, $t6, -1
    b       mss_skip
mss_draw:
    move    $t0, $s3                # two lines? (a \n before \f / the end)
    li      $a2, 210                # the glyphs' y: one line (208 + 2)
mss_scan:
    lbu     $t7, 0($t0)
    beqz    $t7, mss_lay
    beq     $t7, 12, mss_lay
    addiu   $t0, $t0, 1
    bne     $t7, 10, mss_scan
    li      $a2, 198                # two lines (196 + 2)
mss_lay:
    addiu   $s0, $a2, -4            # the band's top
    move    $a0, $s3
    lw      $a1, 0($s1)             # the first glyph
    andi    $a3, $s2, 0x10          # Retrans
    jal     ModSubGlyphs
    la      $t0, g_ModSub
    sh      $v1, 16($t0)            # w[0]
    sh      $zero, 18($t0)          # w[1]
    move    $s3, $v1                # the widest
    lbu     $t7, 0($a0)             # (a0: where the line ended)
    bne     $t7, 10, mss_band
    addiu   $a0, $a0, 1
    move    $a1, $v0
    addiu   $a2, $a2, 12
    jal     ModSubGlyphs
    la      $t0, g_ModSub
    sh      $v1, 18($t0)            # w[1]
    slt     $t6, $s3, $v1
    beqz    $t6, mss_band
    move    $s3, $v1
mss_band:
    beqz    $s3, mss_ret            # (no text: no band)
    sra     $t4, $s3, 1
    li      $t6, 120
    subu    $t6, $t6, $t4           # 128 - w / 2 - 8
    sh      $t6, 8($s1)
    sh      $t6, 0x20($s1)
    addiu   $t6, $t4, 136           # 128 + w / 2 + 8
    sh      $t6, 0x14($s1)
    sh      $t6, 0x2C($s1)
    sh      $s0, 0xA($s1)
    sh      $s0, 0x16($s1)
    li      $t6, 222
    sh      $t6, 0x22($s1)
    sh      $t6, 0x2E($s1)
    li      $t6, 0x11               # DRAW_TPAGE | DRAW_TRANSP
    sh      $t6, 0x32($s1)
mss_ret:
    lw      $ra, 36($sp)
    lw      $s3, 32($sp)
    lw      $s2, 28($sp)
    lw      $s1, 24($sp)
    lw      $s0, 20($sp)
    addiu   $sp, $sp, 40
    jr      $ra
    .end ModSubShow

# ModSubGlyphs(s, p, y, rt): one line of s (up to \n, \f or the end) as
# glyph sprites from p on, centred on x 128 at y. rt: the patch's 8 px
# font (tile c + 0x60, advance g_ModRtW8[c], c = the character - 0x20),
# else the 8x8 font (tile c, 8 px). Returns v0 = the next unused sprite
# (NULL: none left, the rest of the line not drawn), v1 = the width,
# a0 = the line's end; a2 / a3 kept. A leaf: t registers only.
    .align 2
    .globl ModSubGlyphs
    .ent ModSubGlyphs
ModSubGlyphs:
    la      $t8, g_ModSubW8
    lw      $t8, 0($t8)             # the RT 8 px advances
    move    $t0, $a0
    move    $v1, $zero
msg_m:                              # the width
    lbu     $t1, 0($t0)
    beqz    $t1, msg_x
    beq     $t1, 10, msg_x
    beq     $t1, 12, msg_x
    addiu   $t1, $t1, -0x20
    li      $t2, 8
    beqz    $a3, msg_ma
    sltiu   $t3, $t1, 0x60          # MOD_RT8_CHARS
    beqz    $t3, msg_ma
    addu    $t3, $t8, $t1
    lbu     $t2, 0($t3)
msg_ma:
    addu    $v1, $v1, $t2
    addiu   $t0, $t0, 1
    b       msg_m
msg_x:
    sra     $t4, $v1, 1
    li      $t5, 128
    subu    $t5, $t5, $t4           # x
    move    $v0, $a1
msg_p:                              # the glyphs
    lbu     $t1, 0($a0)
    beqz    $t1, msg_ret
    beq     $t1, 10, msg_ret
    beq     $t1, 12, msg_ret
    addiu   $t1, $t1, -0x20
    li      $t2, 8
    move    $t6, $t1                # the tile
    beqz    $a3, msg_pa
    sltiu   $t3, $t1, 0x60          # MOD_RT8_CHARS
    beqz    $t3, msg_pa
    addu    $t3, $t8, $t1
    lbu     $t2, 0($t3)
    addiu   $t6, $t1, 0x60          # MOD_RT8_TILE0
msg_pa:
    beqz    $t1, msg_adv            # a space: no sprite
    beqz    $v0, msg_adv            # no sprite left
    sh      $t5, 8($v0)             # x0
    sh      $a2, 0xA($v0)           # y0
    andi    $t7, $t6, 0xF
    sll     $t7, $t7, 3
    sb      $t7, 0xC($v0)           # u0
    andi    $t7, $t6, 0xF0
    srl     $t7, $t7, 1
    sb      $t7, 0xD($v0)           # v0
    sh      $zero, 0x32($v0)        # DRAW_DEFAULT
    lw      $v0, 0($v0)
msg_adv:
    addu    $t5, $t5, $t2
    addiu   $a0, $a0, 1
    b       msg_p
msg_ret:
    jr      $ra
    .end ModSubGlyphs

    .set pop
    .popsection
