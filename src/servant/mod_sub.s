# SPDX-License-Identifier: AGPL-3.0-or-later
# SOTN Ultimate add-on (step 15): the familiars' subtitles, hand-written
# (included by mod_sub.h; GCC's code for these three was ~1 KB too big for
# the Faerie's slot). The layouts it uses are checked by mod_sub.h's
# MS_CHECKs. .set reorder: as fills the branch / load delay slots.
    .pushsection .text
    .set push
    .set mips1
    .set reorder
    .set at

# ModPlaySfx(id): every sound a familiar plays. A line with a subtitle:
# an XA line (id < 0x600) hooks the sound event entity playing it
# (g_CurrentEntity); a call-out gets a subtitle entity in a free event
# slot (g_Entities[5..7], params 0xFFFF). Both get 3 primitives (two text
# sprites, the band) and ModSubUpdate; the line becomes g_ModSub's.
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
    li      $a1, 3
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
    li      $t3, 128                # the text bands' v
mps_sprt:
    li      $t5, 8                  # u: VRAM x 2
    sb      $t5, 0xC($t0)
    sb      $t3, 0xD($t0)
    li      $t5, 240                # sprite w
    sb      $t5, 0x18($t0)
    li      $t5, 12                 # sprite h
    sb      $t5, 0x19($t0)
    li      $t5, 0x10               # tpage: the cutscene text texture
    sh      $t5, 0x1A($t0)
    li      $t5, 0x1A1              # PAL_UNK_1A1: the cutscene text's
    sh      $t5, 0xE($t0)
    li      $t5, 0x1FE
    sh      $t5, 0x26($t0)          # priority
    li      $t5, 8                  # DRAW_HIDE
    sh      $t5, 0x32($t0)
    lw      $t0, 0($t0)             # next
    addiu   $t3, $t3, 12
    li      $t5, 152
    bne     $t3, $t5, mps_sprt
    li      $t5, 0x03000000         # r0 g0 b0 0, type PRIM_G4 (popup.h)
    sw      $t5, 4($t0)
    sw      $zero, 0x10($t0)        # r1 g1 b1 0
    li      $t5, 0x005F5F5F         # r2 / r3 ... gray
    sw      $t5, 0x1C($t0)
    sw      $t5, 0x28($t0)
    sh      $zero, 0x1A($t0)        # tpage 0: 50/50
    li      $t5, 0x1FD
    sh      $t5, 0x26($t0)
    li      $t5, 8
    sh      $t5, 0x32($t0)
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

# ModSubShow(e, show): the subtitle's primitives (the entity's): the box
# due at g_ModSub.t, its lines drawn into the text bands when the box,
# Dub or font changed; the sprites drawn whole (240 px, the rest colour
# 0, clear), centred; the band (popup.h's, gray) under them.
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
    addu    $s1, $s1, $t1           # p
    move    $s2, $zero              # key (0: hidden)
    beqz    $s3, mss_place
    la      $t0, g_ModSub
    lw      $t1, 0($t0)
    bne     $t1, $s0, mss_place     # not the owner
    jal     ModSubLang
    bltz    $v0, mss_place          # Subtitles off
    la      $t0, g_ModSub
    lw      $t1, 4($t0)             # line
    sll     $t2, $v0, 2
    addu    $t2, $t2, $v0           # dub * 5
    addu    $t1, $t1, $t2
    addiu   $t1, $t1, 2             # d
    lbu     $t3, 0($t1)             # d->str
    li      $t4, 0xFF
    beq     $t3, $t4, mss_place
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
    bne     $t7, $t8, mss_rt
    ori     $s2, $s2, 0x10          # | Retrans << 4
mss_rt:
    lh      $t7, 14($t0)            # key
    beq     $t7, $s2, mss_place
    sh      $s2, 14($t0)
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
    move    $a0, $s3
    move    $a1, $zero
    andi    $a2, $s2, 0x10
    jal     ModSubLineDraw
    la      $t0, g_ModSub
    sh      $v0, 16($t0)            # w[0]
mss_eol:
    lbu     $t7, 0($s3)
    beqz    $t7, mss_one
    beq     $t7, 10, mss_two        # \n
    beq     $t7, 12, mss_one        # \f
    addiu   $s3, $s3, 1
    b       mss_eol
mss_one:
    move    $v0, $zero
    b       mss_w1
mss_two:
    addiu   $a0, $s3, 1
    li      $a1, 1
    andi    $a2, $s2, 0x10
    jal     ModSubLineDraw
mss_w1:
    la      $t0, g_ModSub
    sh      $v0, 18($t0)            # w[1]
mss_place:
    la      $t0, g_ModSub
    lh      $t1, 16($t0)            # w[0]
    lh      $t2, 18($t0)            # w[1]
    li      $t3, 208                # y: one line
    beqz    $t2, mss_y
    li      $t3, 196                # two lines
mss_y:
    li      $t5, 128
    sra     $t4, $t1, 1
    subu    $t4, $t5, $t4
    sh      $t4, 8($s1)             # x0
    sh      $t3, 0xA($s1)           # y0
    li      $t6, 8                  # DRAW_HIDE
    beqz    $s2, mss_d0
    beqz    $t1, mss_d0
    move    $t6, $zero              # DRAW_DEFAULT
mss_d0:
    sh      $t6, 0x32($s1)
    lw      $s1, 0($s1)             # the second line's sprite
    sra     $t4, $t2, 1
    subu    $t4, $t5, $t4
    sh      $t4, 8($s1)
    addiu   $t7, $t3, 12
    sh      $t7, 0xA($s1)
    li      $t6, 8
    beqz    $s2, mss_d1
    beqz    $t2, mss_d1
    move    $t6, $zero
mss_d1:
    sh      $t6, 0x32($s1)
    lw      $s1, 0($s1)             # the band
    move    $t4, $t1                # max(w[0], w[1])
    slt     $t6, $t1, $t2
    beqz    $t6, mss_w
    move    $t4, $t2
mss_w:
    sra     $t4, $t4, 1
    li      $t6, 120
    subu    $t6, $t6, $t4           # 128 - w / 2 - 8
    sh      $t6, 8($s1)
    sh      $t6, 0x20($s1)
    addiu   $t6, $t4, 136           # 128 + w / 2 + 8
    sh      $t6, 0x14($s1)
    sh      $t6, 0x2C($s1)
    addiu   $t6, $t3, -2
    sh      $t6, 0xA($s1)
    sh      $t6, 0x16($s1)
    li      $t6, 222
    sh      $t6, 0x22($s1)
    sh      $t6, 0x2E($s1)
    li      $t6, 8                  # DRAW_HIDE
    beqz    $s2, mss_d2
    li      $t6, 0x11               # DRAW_TPAGE | DRAW_TRANSP
mss_d2:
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

# ModSubLineDraw(s, line, rt): one line of s (up to \n, \f or the end)
# into text band `line` (VRAM 2, 0x180 + 12 * line); returns its width.
# rt: the RT pack's ModRtText (12 px; ASCII letters / spaces, Shift-JIS
# punctuation via g_ModSubPunct / g_ModSubSjis) into the strip at
# 0x801E8000, uploaded; else (or if a glyph is missing) the 8x8 font's
# glyphs copied from VRAM 0x380, 0xF0 (as the US cutscenes).
    .align 2
    .globl ModSubLineDraw
    .ent ModSubLineDraw
ModSubLineDraw:
    addiu   $sp, $sp, -112          # 16 rect, 24 buf[72], 96 saves
    sw      $ra, 108($sp)
    sw      $s2, 104($sp)
    sw      $s1, 100($sp)
    sw      $s0, 96($sp)
    move    $s0, $a0                # s
    sll     $s1, $a1, 1
    addu    $s1, $s1, $a1
    sll     $s1, $s1, 2
    addiu   $s1, $s1, 0x180         # the band's VRAM y
    li      $t0, 0x801E8000         # the strip (DEMO_KEY_PTR)
    addiu   $t1, $t0, 1800          # 120 B x 15 rows
mld_clr:
    sw      $zero, 0($t0)
    addiu   $t0, $t0, 4
    bne     $t0, $t1, mld_clr
    move    $s2, $zero              # ModRtText's 1 + width
    beqz    $a2, mld_up
    addiu   $t2, $sp, 24            # buf
    move    $t3, $s0
mld_cvt:
    lbu     $t4, 0($t3)
    addiu   $t3, $t3, 1
    beqz    $t4, mld_rt
    beq     $t4, 10, mld_rt
    beq     $t4, 12, mld_rt
    la      $t5, g_ModSubPunct
    la      $t6, g_ModSubSjis
mld_pun:
    lbu     $t7, 0($t5)
    beqz    $t7, mld_put
    beq     $t7, $t4, mld_sj
    addiu   $t5, $t5, 1
    addiu   $t6, $t6, 2
    b       mld_pun
mld_sj:
    lhu     $t7, 0($t6)
    srl     $t8, $t7, 8
    sb      $t8, 0($t2)
    addiu   $t2, $t2, 1
    move    $t4, $t7
mld_put:
    sb      $t4, 0($t2)
    addiu   $t2, $t2, 1
    b       mld_cvt
mld_rt:
    sb      $zero, 0($t2)
    li      $t0, 0x8013794C         # DRA menu.c D_8013794C: its line
    lw      $s2, 0($t0)
    li      $t1, 0x801E8000
    sw      $t1, 0($t0)
    addiu   $a0, $sp, 24
    li      $a1, 120
    li      $t9, 0x8013B6A0         # MOD_RT_FONT_ADDR: ModRtText
    jalr    $t9
    li      $t0, 0x8013794C
    sw      $s2, 0($t0)
    move    $s2, $v0
mld_up:
    li      $t0, 2
    sh      $t0, 16($sp)            # rect.x
    sh      $s1, 18($sp)            # rect.y
    li      $t0, 60
    sh      $t0, 20($sp)            # rect.w
    li      $t0, 12
    sh      $t0, 22($sp)            # rect.h
    addiu   $a0, $sp, 16
    li      $a1, 0x801E8000 + 2 * 120   # its rows 2..13
    jal     LoadImage
    move    $a0, $zero
    jal     DrawSync
    addiu   $v0, $s2, -1
    bnez    $s2, mld_ret            # ModRtText drew it
    li      $t0, 2
    sh      $t0, 20($sp)
    li      $t0, 8
    sh      $t0, 22($sp)
    move    $s2, $zero              # i
mld_ch:
    addu    $t0, $s0, $s2
    lbu     $t1, 0($t0)
    beqz    $t1, mld_w8
    beq     $t1, 10, mld_w8
    beq     $t1, 12, mld_w8
    andi    $t2, $t1, 0xF
    sll     $t2, $t2, 1
    addiu   $t2, $t2, 0x380
    sh      $t2, 16($sp)            # the glyph's VRAM x
    andi    $t2, $t1, 0xF0
    srl     $t2, $t2, 1
    addiu   $t2, $t2, 0xF0
    sh      $t2, 18($sp)            # its y
    addiu   $a0, $sp, 16
    sll     $a1, $s2, 1
    addiu   $a1, $a1, 2
    addiu   $a2, $s1, 2
    jal     MoveImage
    addiu   $s2, $s2, 1
    b       mld_ch
mld_w8:
    sll     $v0, $s2, 3
mld_ret:
    lw      $ra, 108($sp)
    lw      $s2, 104($sp)
    lw      $s1, 100($sp)
    lw      $s0, 96($sp)
    addiu   $sp, $sp, 112
    jr      $ra
    .end ModSubLineDraw

    .set pop
    .popsection
