/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - assem_ppc.c                                             *
 *   32-bit PowerPC (big-endian, classic FPU, no AltiVec) backend for      *
 *   Ari64's new_dynarec. Structure follows arm/assem_arm.c                *
 *   (Copyright (C) 2009-2011 Ari64). See ppc/DESIGN.md.                   *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.          *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/* ease access to fp-addressed variables */
#define fp_cycle_count         (offsetof(struct new_dynarec_hot_state, cycle_count))
#define fp_pending_exception   (offsetof(struct new_dynarec_hot_state, pending_exception))
#define fp_pcaddr              (offsetof(struct new_dynarec_hot_state, pcaddr))
#define fp_stop                (offsetof(struct new_dynarec_hot_state, stop))
#define fp_invc_ptr            (offsetof(struct new_dynarec_hot_state, invc_ptr))
#define fp_fcr31               (offsetof(struct new_dynarec_hot_state, cp1_fcr31))
#define fp_regs                (offsetof(struct new_dynarec_hot_state, regs))
#define fp_hi                  (offsetof(struct new_dynarec_hot_state, hi))
#define fp_lo                  (offsetof(struct new_dynarec_hot_state, lo))
#define fp_cp0_regs(x)         ((offsetof(struct new_dynarec_hot_state, cp0_regs)) + (x)*sizeof(uint32_t))
#define fp_rounding_modes      (offsetof(struct new_dynarec_hot_state, rounding_modes))
#define fp_fake_pc             (offsetof(struct new_dynarec_hot_state, fake_pc))
#define fp_ram_offset          (offsetof(struct new_dynarec_hot_state, ram_offset))
#define fp_mini_ht(x,y)        ((offsetof(struct new_dynarec_hot_state, mini_ht)) + 4*((y)*32+(x)))
#define fp_memory_map          (offsetof(struct new_dynarec_hot_state, memory_map))

/* Offsets of the two halves of a 64-bit value in memory (big-endian host) */
#define fp_half(r)             (((r)&64) ? ND_HI_OFS : ND_LO_OFS)

static void invalidate_addr(u_int addr);

/* ------------------------------------------------------------------------ */
/* Registers                                                                */
/* ------------------------------------------------------------------------ */

/* virtual host register index -> physical PowerPC GPR (see assem_ppc.h) */
static const signed char ppc_reg[32] = {
   3,  4,  5,  6,  7,  8,  9, 10,   /*  0.. 7 */
  11, 12, 31, 14, 15, 16, 17, 18,   /*  8..15 (10 = EXCLUDE_REG) */
  19, 20, 21, 22, 23, 24, 25, 26,   /* 16..23 */
  27, 28, 29, -1, -1, -1, 30, 31    /* 24..26, -, -, -, HOST_TEMPREG, FP */
};

#define PR(r) ppc_phys(r)
static u_int ppc_phys(int r)
{
  assert(r>=0&&r<32);
  assert(ppc_reg[r]>0);
  return (u_int)ppc_reg[r];
}

static const char regname[32][6] = {
  "r3","r4","r5","r6","r7","r8","r9","r10",
  "r11","r12","(fp)","r14","r15","r16","r17","r18",
  "r19","r20","r21","r22","r23","r24","r25","r26",
  "r27","r28","r29","?","?","?","r30","r31"};

/* r0 is the emitter's private scratch register. It is never used as a base
   register (RA=0 means literal zero in loads/stores and addi/addis). */
#define R0 0

/* Linkage routines generated at start-up at the end of the code cache. */
enum {
  LK_ENTER, LK_STOP, LK_JUMP_VADDR, LK_VERIFY_CODE, LK_CC_INTERRUPT,
  LK_DO_INTERRUPT, LK_FP_EXCEPTION, LK_JUMP_SYSCALL, LK_JUMP_ERET,
  LK_DYNA_LINKER, LK_DYNA_LINKER_DS, LK_BREAKPOINT, LK_COUNT
};
static uintptr_t ppc_linkage[LK_COUNT];
static u_int jump_vaddr_reg[32];

/* Names used by the generic part (declarations are disabled there for PPC) */
#define verify_code    (*(void (*)(void))ppc_linkage[LK_VERIFY_CODE])
#define cc_interrupt   (*(void (*)(void))ppc_linkage[LK_CC_INTERRUPT])
#define do_interrupt   (*(void (*)(void))ppc_linkage[LK_DO_INTERRUPT])
#define fp_exception   (*(void (*)(void))ppc_linkage[LK_FP_EXCEPTION])
#define jump_syscall   (*(void (*)(void))ppc_linkage[LK_JUMP_SYSCALL])
#define jump_eret      (*(void (*)(void))ppc_linkage[LK_JUMP_ERET])
#define dyna_linker    (*(void (*)(void))ppc_linkage[LK_DYNA_LINKER])
#define dyna_linker_ds (*(void (*)(void))ppc_linkage[LK_DYNA_LINKER_DS])
#define breakpoint     (*(void (*)(void))ppc_linkage[LK_BREAKPOINT])

/* Stack frame created by the entry routine. Generated code runs with r1
   pointing to it, so C helpers can be called directly. */
#define FRAME_SIZE      96
#define FRAME_LR_VERIFY 8    /* LR save slot of verify_code */
#define FRAME_LR_CC     12   /* LR save slot of cc_interrupt */
#define FRAME_GPR_SAVE  24   /* r14..r31 (18 words) */

static unsigned int needs_clear_cache[1<<(TARGET_SIZE_2-17)];

/* ------------------------------------------------------------------------ */
/* Instruction encoding (physical registers)                                */
/* ------------------------------------------------------------------------ */

static void output_w32(u_int word)
{
  *((u_int *)out)=word;
  out+=4;
}

#define D_FORM(op,rt,ra,imm)  (((u_int)(op)<<26)|((u_int)(rt)<<21)|((u_int)(ra)<<16)|((u_int)(imm)&0xffff))
#define X_FORM(rt,ra,rb,xo,rc) ((31u<<26)|((u_int)(rt)<<21)|((u_int)(ra)<<16)|((u_int)(rb)<<11)|((u_int)(xo)<<1)|(rc))
#define M_FORM(op,rs,ra,sh,mb,me,rc) (((u_int)(op)<<26)|((u_int)(rs)<<21)|((u_int)(ra)<<16)|((u_int)(sh)<<11)|((u_int)(mb)<<6)|((u_int)(me)<<1)|(rc))

#define PPC_NOP      0x60000000u
#define PPC_TRAP     0x7fe00008u
#define PPC_BCTR     0x4e800420u
#define PPC_BCTRL    0x4e800421u
#define PPC_BLR      0x4e800020u

/* CR bits (cr0: signed compare / record forms, cr1: unsigned compare) */
#define CR0_LT 0
#define CR0_GT 1
#define CR0_EQ 2
#define CR1_LT 4
#define CR6_LT 24
#define CR7_LT 28
#define CR7_GT 29
#define CR7_EQ 30
#define BO_TRUE  12
#define BO_FALSE 4

static void p_addi(u_int rt,u_int ra,int imm)  { assert(ra!=0); output_w32(D_FORM(14,rt,ra,imm)); }
static void p_addis(u_int rt,u_int ra,int imm) { output_w32(D_FORM(15,rt,ra,imm)); }
static void p_addic(u_int rt,u_int ra,int imm) { output_w32(D_FORM(12,rt,ra,imm)); }
static void p_subfic(u_int rt,u_int ra,int imm){ output_w32(D_FORM(8,rt,ra,imm)); }
static void p_li(u_int rt,int imm)             { output_w32(D_FORM(14,rt,0,imm)); }
static void p_lis(u_int rt,int imm)            { output_w32(D_FORM(15,rt,0,imm)); }
static void p_ori(u_int ra,u_int rs,u_int imm) { output_w32(D_FORM(24,rs,ra,imm)); }
static void p_oris(u_int ra,u_int rs,u_int imm){ output_w32(D_FORM(25,rs,ra,imm)); }
static void p_xori(u_int ra,u_int rs,u_int imm){ output_w32(D_FORM(26,rs,ra,imm)); }
static void p_xoris(u_int ra,u_int rs,u_int imm){ output_w32(D_FORM(27,rs,ra,imm)); }
static void p_andi_(u_int ra,u_int rs,u_int imm){ output_w32(D_FORM(28,rs,ra,imm)); }
static void p_andis_(u_int ra,u_int rs,u_int imm){ output_w32(D_FORM(29,rs,ra,imm)); }
static void p_cmpwi(u_int bf,u_int ra,int imm) { output_w32(D_FORM(11,bf<<2,ra,imm)); }
static void p_cmplwi(u_int bf,u_int ra,u_int imm){ output_w32(D_FORM(10,bf<<2,ra,imm)); }
static void p_cmpw(u_int bf,u_int ra,u_int rb) { output_w32(X_FORM(bf<<2,ra,rb,0,0)); }
static void p_cmplw(u_int bf,u_int ra,u_int rb){ output_w32(X_FORM(bf<<2,ra,rb,32,0)); }

static void p_lwz(u_int rt,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(32,rt,ra,d)); }
static void p_lbz(u_int rt,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(34,rt,ra,d)); }
static void p_lhz(u_int rt,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(40,rt,ra,d)); }
static void p_lha(u_int rt,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(42,rt,ra,d)); }
static void p_stw(u_int rs,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(36,rs,ra,d)); }
static void p_stb(u_int rs,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(38,rs,ra,d)); }
static void p_sth(u_int rs,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(44,rs,ra,d)); }
static void p_stwu(u_int rs,int d,u_int ra){ assert(ra!=0); output_w32(D_FORM(37,rs,ra,d)); }
static void p_lmw(u_int rt,int d,u_int ra) { assert(ra!=0); output_w32(D_FORM(46,rt,ra,d)); }
static void p_stmw(u_int rs,int d,u_int ra){ assert(ra!=0); output_w32(D_FORM(47,rs,ra,d)); }
static void p_lwzx(u_int rt,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rt,ra,rb,23,0)); }
static void p_lbzx(u_int rt,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rt,ra,rb,87,0)); }
static void p_lhzx(u_int rt,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rt,ra,rb,279,0)); }
static void p_lhax(u_int rt,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rt,ra,rb,343,0)); }
static void p_stwx(u_int rs,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rs,ra,rb,151,0)); }
static void p_stbx(u_int rs,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rs,ra,rb,215,0)); }
static void p_sthx(u_int rs,u_int ra,u_int rb) { assert(ra!=0); output_w32(X_FORM(rs,ra,rb,407,0)); }

/* XO-form arithmetic: rt = f(ra, rb) */
static void p_add(u_int rt,u_int ra,u_int rb)   { output_w32(X_FORM(rt,ra,rb,266,0)); }
static void p_addc(u_int rt,u_int ra,u_int rb)  { output_w32(X_FORM(rt,ra,rb,10,0)); }
static void p_adde(u_int rt,u_int ra,u_int rb)  { output_w32(X_FORM(rt,ra,rb,138,0)); }
static void p_addze(u_int rt,u_int ra)          { output_w32(X_FORM(rt,ra,0,202,0)); }
static void p_addme(u_int rt,u_int ra)          { output_w32(X_FORM(rt,ra,0,234,0)); }
static void p_subf(u_int rt,u_int ra,u_int rb)  { output_w32(X_FORM(rt,ra,rb,40,0)); }  /* rb-ra */
static void p_subfc(u_int rt,u_int ra,u_int rb) { output_w32(X_FORM(rt,ra,rb,8,0)); }
static void p_subfe(u_int rt,u_int ra,u_int rb) { output_w32(X_FORM(rt,ra,rb,136,0)); }
static void p_subfze(u_int rt,u_int ra)         { output_w32(X_FORM(rt,ra,0,200,0)); }
static void p_subfme(u_int rt,u_int ra)         { output_w32(X_FORM(rt,ra,0,232,0)); }
static void p_neg(u_int rt,u_int ra)            { output_w32(X_FORM(rt,ra,0,104,0)); }
static void p_mullw(u_int rt,u_int ra,u_int rb) { output_w32(X_FORM(rt,ra,rb,235,0)); }
static void p_mulhw(u_int rt,u_int ra,u_int rb) { output_w32(X_FORM(rt,ra,rb,75,0)); }
static void p_mulhwu(u_int rt,u_int ra,u_int rb){ output_w32(X_FORM(rt,ra,rb,11,0)); }
static void p_divw(u_int rt,u_int ra,u_int rb)  { output_w32(X_FORM(rt,ra,rb,491,0)); }
static void p_divwu(u_int rt,u_int ra,u_int rb) { output_w32(X_FORM(rt,ra,rb,459,0)); }

/* X-form logical: ra = f(rs, rb) */
static void p_and(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,28,0)); }
static void p_and_(u_int ra,u_int rs,u_int rb)  { output_w32(X_FORM(rs,ra,rb,28,1)); }
static void p_andc(u_int ra,u_int rs,u_int rb)  { output_w32(X_FORM(rs,ra,rb,60,0)); }
static void p_or(u_int ra,u_int rs,u_int rb)    { output_w32(X_FORM(rs,ra,rb,444,0)); }
static void p_or_(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,444,1)); }
static void p_nor(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,124,0)); }
static void p_xor(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,316,0)); }
static void p_slw(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,24,0)); }
static void p_srw(u_int ra,u_int rs,u_int rb)   { output_w32(X_FORM(rs,ra,rb,536,0)); }
static void p_sraw(u_int ra,u_int rs,u_int rb)  { output_w32(X_FORM(rs,ra,rb,792,0)); }
static void p_srawi(u_int ra,u_int rs,u_int sh) { output_w32(X_FORM(rs,ra,sh,824,0)); }
static void p_extsb(u_int ra,u_int rs)          { output_w32(X_FORM(rs,ra,0,954,0)); }
static void p_mr(u_int ra,u_int rs)             { if(ra!=rs) p_or(ra,rs,rs); }
static void p_rlwinm(u_int ra,u_int rs,u_int sh,u_int mb,u_int me) { output_w32(M_FORM(21,rs,ra,sh,mb,me,0)); }
static void p_rlwinm_(u_int ra,u_int rs,u_int sh,u_int mb,u_int me){ output_w32(M_FORM(21,rs,ra,sh,mb,me,1)); }
static void p_rlwimi(u_int ra,u_int rs,u_int sh,u_int mb,u_int me) { output_w32(M_FORM(20,rs,ra,sh,mb,me,0)); }
static void p_slwi(u_int ra,u_int rs,u_int n) { p_rlwinm(ra,rs,n,0,31-n); }
static void p_srwi(u_int ra,u_int rs,u_int n) { p_rlwinm(ra,rs,(32-n)&31,n,31); }

static void p_mtctr(u_int rs) { output_w32(0x7c0903a6u|(rs<<21)); }
static void p_mtlr(u_int rs)  { output_w32(0x7c0803a6u|(rs<<21)); }
static void p_mflr(u_int rt)  { output_w32(0x7c0802a6u|(rt<<21)); }
static void p_mfcr(u_int rt)  { output_w32(0x7c000026u|(rt<<21)); }
static void p_crand(u_int bt,u_int ba,u_int bb) { output_w32((19u<<26)|(bt<<21)|(ba<<16)|(bb<<11)|(257u<<1)); }
static void p_cror(u_int bt,u_int ba,u_int bb)  { output_w32((19u<<26)|(bt<<21)|(ba<<16)|(bb<<11)|(449u<<1)); }

/* bc with a short displacement (in bytes, relative to this instruction) */
static void p_bc(u_int bo,u_int bi,int disp)
{
  assert(disp>=-32768&&disp<32768&&(disp&3)==0);
  output_w32((16u<<26)|(bo<<21)|(bi<<16)|((u_int)disp&0xfffc));
}
/* emit a bc with unknown forward displacement, return its address */
static u_int *p_bc_fwd(u_int bo,u_int bi)
{
  u_int *p=(u_int *)out;
  output_w32((16u<<26)|(bo<<21)|(bi<<16));
  return p;
}
static void p_bc_here(u_int *p)
{
  int disp=(int)((u_char *)out-(u_char *)p);
  assert(disp>0&&disp<32768);
  *p|=(u_int)disp&0xfffc;
}

static int is_b(u_int insn)  { return (insn&0xfc000003u)==0x48000000u; }
static int is_skip_bc(u_int insn) { return (insn&0xfc00ffffu)==0x40000008u; }
static int is_lis(u_int insn, u_int rt) { return (insn&0xffff0000u)==(0x3c000000u|(rt<<21)); }
static int is_ori(u_int insn, u_int ra) { return (insn&0xfc1f0000u)==(0x60000000u|(ra<<16)); }

static int b_in_range(intptr_t from,intptr_t to)
{
  intptr_t off=to-from;
  return off>=-33554432&&off<33554432;
}
static u_int genb(intptr_t from,intptr_t to)
{
  if((uintptr_t)to<4096) return 0x48000000u;  /* placeholder, patched later */
  assert(b_in_range(from,to));
  return 0x48000000u|((u_int)(to-from)&0x03fffffcu);
}

/* load a 32-bit constant, always as lis+ori (patchable) */
static void p_movimm_fixed(u_int rt,u_int imm)
{
  assert(rt!=0);
  p_lis(rt,(int)(imm>>16));
  p_ori(rt,rt,imm&0xffff);
}
static void p_movimm(u_int rt,u_int imm)
{
  if((int)imm>=-32768&&(int)imm<32768) p_li(rt,(int)imm);
  else {
    p_lis(rt,(int)(imm>>16));
    if(imm&0xffff) p_ori(rt,rt,imm&0xffff);
  }
}

/* absolute call / jump through CTR (r0 is clobbered) */
static void p_call(uintptr_t a)
{
  if(b_in_range((intptr_t)out,(intptr_t)a)) {
    output_w32(genb((intptr_t)out,(intptr_t)a)|1);
  }else{
    p_movimm(R0,(u_int)a);
    p_mtctr(R0);
    output_w32(PPC_BCTRL);
  }
}
static void p_jump(uintptr_t a)
{
  if((uintptr_t)a<4096||b_in_range((intptr_t)out,(intptr_t)a)) {
    output_w32(genb((intptr_t)out,(intptr_t)a));
  }else{
    p_movimm(R0,(u_int)a);
    p_mtctr(R0);
    output_w32(PPC_BCTR);
  }
}

static void cache_flush(char* start, char* end)
{
  /* 32 bytes is the smallest L1 line size of the supported cores
     (G3/G4/e300/e500: 32, e5500: 64), so this covers every line. */
  uintptr_t p;
  uintptr_t s=(uintptr_t)start&~(uintptr_t)31;
  for(p=s;p<(uintptr_t)end;p+=32) __asm__ __volatile__("dcbst 0,%0" : : "r"(p) : "memory");
  __asm__ __volatile__("sync" : : : "memory");
  for(p=s;p<(uintptr_t)end;p+=32) __asm__ __volatile__("icbi 0,%0" : : "r"(p) : "memory");
  __asm__ __volatile__("sync\n\tisync" : : : "memory");
}

/* ------------------------------------------------------------------------ */
/* Linker                                                                   */
/* ------------------------------------------------------------------------ */

/* Jumps are 'b target', conditional jumps 'bc !cond,+8 ; b target'.
   Return the address of the patchable 'b' (or lis of a lis/ori pair). */
static u_int *branch_slot(intptr_t addr)
{
  u_int *ptr=(u_int *)addr;
  if(is_skip_bc(*ptr)) ptr++;
  return ptr;
}

static void set_jump_target(intptr_t addr,uintptr_t target)
{
  if(addr==0) return;
  u_int *ptr=branch_slot(addr);
  if(is_b(*ptr)) {
    assert(b_in_range((intptr_t)ptr,(intptr_t)target));
    *ptr=(*ptr&0xfc000003u)|((u_int)(target-(uintptr_t)ptr)&0x03fffffcu);
  }
  else if((*ptr>>26)==15) {
    /* lis/ori pair loading a host address (mini_ht return address) */
    assert((ptr[1]>>26)==24);
    ptr[0]=(ptr[0]&0xffff0000u)|((u_int)target>>16);
    ptr[1]=(ptr[1]&0xffff0000u)|((u_int)target&0xffff);
  }
  else {
    DebugMessage(M64MSG_ERROR, "set_jump_target: unknown instruction %08x at %p", *ptr, (void*)ptr);
    assert(0);
  }
}

/* extjump stub layout (see emit_extjump2):
     +0 lis r4,target@h   +4 ori r4,r4,target@l
     +8 lis r3,src@h     +12 ori r3,r3,src@l
    +16 b dyna_linker */
static u_int *stub_src(void *stub)
{
  u_int *s=(u_int *)stub;
  assert(is_lis(s[0],4)&&is_ori(s[1],4));
  assert(is_lis(s[2],3)&&is_ori(s[3],3));
  return (u_int *)(((s[2]&0xffff)<<16)|(s[3]&0xffff));
}

static void *add_pointer(void *src, void* addr)
{
  u_int *ptr=(u_int *)src;
  assert(is_b(*ptr));
  int offset=((int)(*ptr<<6))>>6;
  offset&=~3;
  void *stub=(void *)((u_char *)ptr+offset);
  assert(stub_src(stub)==ptr);
  set_jump_target((intptr_t)ptr,(uintptr_t)addr);
  cache_flush((char *)ptr,(char *)ptr+4);
  return stub;
}

static void *kill_pointer(void *stub)
{
  u_int *i_ptr=stub_src(stub);
  assert(is_b(*i_ptr));
  set_jump_target((intptr_t)i_ptr,(uintptr_t)stub);
  return i_ptr;
}

static uintptr_t get_pointer(void *stub)
{
  u_int *i_ptr=stub_src(stub);
  assert(is_b(*i_ptr));
  int offset=((int)(*i_ptr<<6))>>6;
  offset&=~3;
  return (uintptr_t)i_ptr+offset;
}

/* Literal pool (not used: constants are built with lis/ori) */
static void literal_pool(int n) { (void)n; }
static void literal_pool_jumpover(int n) { (void)n; }

/* ------------------------------------------------------------------------ */
/* Register allocation (generic, from the ARM backend)                      */
/* ------------------------------------------------------------------------ */

/* Register allocation */

// Note: registers are allocated clean (unmodified state)
// if you intend to modify the register, you must call dirty_reg().
static void alloc_reg(struct regstat *cur,int i,signed char reg)
{
  int r,hr;
  int preferred_reg = (reg&7);
  if(reg==CCREG) preferred_reg=HOST_CCREG;
  if(reg==PTEMP||reg==FTEMP) preferred_reg=9; // r12

  // Don't allocate unused registers
  if((cur->u>>reg)&1) return;

  // see if it's already allocated
  for(hr=0;hr<HOST_REGS;hr++)
  {
    if(cur->regmap[hr]==reg) return;
  }

  // Keep the same mapping if the register was already allocated in a loop
  preferred_reg = loop_reg(i,reg,preferred_reg);

  // Try to allocate the preferred register
  if(cur->regmap[preferred_reg]==-1) {
    cur->regmap[preferred_reg]=reg;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }
  r=cur->regmap[preferred_reg];
  if(r<64&&((cur->u>>r)&1)) {
    cur->regmap[preferred_reg]=reg;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }
  if(r>=64&&((cur->uu>>(r&63))&1)) {
    cur->regmap[preferred_reg]=reg;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }

  // Clear any unneeded registers
  // We try to keep the mapping consistent, if possible, because it
  // makes branches easier (especially loops).  So we try to allocate
  // first (see above) before removing old mappings.  If this is not
  // possible then go ahead and clear out the registers that are no
  // longer needed.
  for(hr=0;hr<HOST_REGS;hr++)
  {
    r=cur->regmap[hr];
    if(r>=0) {
      if(r<64) {
        if((cur->u>>r)&1) {cur->regmap[hr]=-1;break;}
      }
      else
      {
        if((cur->uu>>(r&63))&1) {cur->regmap[hr]=-1;break;}
      }
    }
  }
  // Try to allocate any available register, but prefer
  // registers that have not been used recently.
  if(i>0) {
    for(hr=0;hr<HOST_REGS;hr++) {
      if(hr!=EXCLUDE_REG&&cur->regmap[hr]==-1) {
        if(regs[i-1].regmap[hr]!=rs1[i-1]&&regs[i-1].regmap[hr]!=rs2[i-1]&&regs[i-1].regmap[hr]!=rt1[i-1]&&regs[i-1].regmap[hr]!=rt2[i-1]) {
          cur->regmap[hr]=reg;
          cur->dirty&=~(1<<hr);
          cur->isconst&=~(1<<hr);
          return;
        }
      }
    }
  }
  // Try to allocate any available register
  for(hr=0;hr<HOST_REGS;hr++) {
    if(hr!=EXCLUDE_REG&&cur->regmap[hr]==-1) {
      cur->regmap[hr]=reg;
      cur->dirty&=~(1<<hr);
      cur->isconst&=~(1<<hr);
      return;
    }
  }

  // Ok, now we have to evict someone
  // Pick a register we hopefully won't need soon
  u_char hsn[MAXREG+1];
  memset(hsn,10,sizeof(hsn));
  int j;
  lsn(hsn,i,&preferred_reg);
  if(i>0) {
    // Don't evict the cycle count at entry points, otherwise the entry
    // stub will have to write it.
    if(bt[i]&&hsn[CCREG]>2) hsn[CCREG]=2;
    if(i>1&&hsn[CCREG]>2&&(itype[i-2]==RJUMP||itype[i-2]==UJUMP||itype[i-2]==CJUMP||itype[i-2]==SJUMP||itype[i-2]==FJUMP)) hsn[CCREG]=2;
    for(j=10;j>=3;j--)
    {
      // Alloc preferred register if available
      if(hsn[r=cur->regmap[preferred_reg]&63]==j) {
        for(hr=0;hr<HOST_REGS;hr++) {
          // Evict both parts of a 64-bit register
          if((cur->regmap[hr]&63)==r) {
            cur->regmap[hr]=-1;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
          }
        }
        cur->regmap[preferred_reg]=reg;
        return;
      }
      for(r=1;r<=MAXREG;r++)
      {
        if(hsn[r]==j&&r!=rs1[i-1]&&r!=rs2[i-1]&&r!=rt1[i-1]&&r!=rt2[i-1]) {
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||j<hsn[CCREG]) {
              if(cur->regmap[hr]==r+64) {
                cur->regmap[hr]=reg;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||j<hsn[CCREG]) {
              if(cur->regmap[hr]==r) {
                cur->regmap[hr]=reg;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
        }
      }
    }
  }
  for(j=10;j>=0;j--)
  {
    for(r=1;r<=MAXREG;r++)
    {
      if(hsn[r]==j) {
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r+64) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
      }
    }
  }
  DebugMessage(M64MSG_ERROR, "This shouldn't happen (alloc_reg)");exit(1);
}

static void alloc_reg64(struct regstat *cur,int i,signed char reg)
{
  int preferred_reg = 8+(reg&1);
  int r,hr;

  // allocate the lower 32 bits
  alloc_reg(cur,i,reg);

  // Don't allocate unused registers
  if((cur->uu>>reg)&1) return;

  // see if the upper half is already allocated
  for(hr=0;hr<HOST_REGS;hr++)
  {
    if(cur->regmap[hr]==reg+64) return;
  }

  // Keep the same mapping if the register was already allocated in a loop
  preferred_reg = loop_reg(i,reg,preferred_reg);

  // Try to allocate the preferred register
  if(cur->regmap[preferred_reg]==-1) {
    cur->regmap[preferred_reg]=reg|64;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }
  r=cur->regmap[preferred_reg];
  if(r<64&&((cur->u>>r)&1)) {
    cur->regmap[preferred_reg]=reg|64;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }
  if(r>=64&&((cur->uu>>(r&63))&1)) {
    cur->regmap[preferred_reg]=reg|64;
    cur->dirty&=~(1<<preferred_reg);
    cur->isconst&=~(1<<preferred_reg);
    return;
  }

  // Clear any unneeded registers
  // We try to keep the mapping consistent, if possible, because it
  // makes branches easier (especially loops).  So we try to allocate
  // first (see above) before removing old mappings.  If this is not
  // possible then go ahead and clear out the registers that are no
  // longer needed.
  for(hr=HOST_REGS-1;hr>=0;hr--)
  {
    r=cur->regmap[hr];
    if(r>=0) {
      if(r<64) {
        if((cur->u>>r)&1) {cur->regmap[hr]=-1;break;}
      }
      else
      {
        if((cur->uu>>(r&63))&1) {cur->regmap[hr]=-1;break;}
      }
    }
  }
  // Try to allocate any available register, but prefer
  // registers that have not been used recently.
  if(i>0) {
    for(hr=0;hr<HOST_REGS;hr++) {
      if(hr!=EXCLUDE_REG&&cur->regmap[hr]==-1) {
        if(regs[i-1].regmap[hr]!=rs1[i-1]&&regs[i-1].regmap[hr]!=rs2[i-1]&&regs[i-1].regmap[hr]!=rt1[i-1]&&regs[i-1].regmap[hr]!=rt2[i-1]) {
          cur->regmap[hr]=reg|64;
          cur->dirty&=~(1<<hr);
          cur->isconst&=~(1<<hr);
          return;
        }
      }
    }
  }
  // Try to allocate any available register
  for(hr=0;hr<HOST_REGS;hr++) {
    if(hr!=EXCLUDE_REG&&cur->regmap[hr]==-1) {
      cur->regmap[hr]=reg|64;
      cur->dirty&=~(1<<hr);
      cur->isconst&=~(1<<hr);
      return;
    }
  }

  // Ok, now we have to evict someone
  // Pick a register we hopefully won't need soon
  u_char hsn[MAXREG+1];
  memset(hsn,10,sizeof(hsn));
  int j;
  lsn(hsn,i,&preferred_reg);
  if(i>0) {
    // Don't evict the cycle count at entry points, otherwise the entry
    // stub will have to write it.
    if(bt[i]&&hsn[CCREG]>2) hsn[CCREG]=2;
    if(i>1&&hsn[CCREG]>2&&(itype[i-2]==RJUMP||itype[i-2]==UJUMP||itype[i-2]==CJUMP||itype[i-2]==SJUMP||itype[i-2]==FJUMP)) hsn[CCREG]=2;
    for(j=10;j>=3;j--)
    {
      // Alloc preferred register if available
      if(hsn[r=cur->regmap[preferred_reg]&63]==j) {
        for(hr=0;hr<HOST_REGS;hr++) {
          // Evict both parts of a 64-bit register
          if((cur->regmap[hr]&63)==r) {
            cur->regmap[hr]=-1;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
          }
        }
        cur->regmap[preferred_reg]=reg|64;
        return;
      }
      for(r=1;r<=MAXREG;r++)
      {
        if(hsn[r]==j&&r!=rs1[i-1]&&r!=rs2[i-1]&&r!=rt1[i-1]&&r!=rt2[i-1]) {
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||j<hsn[CCREG]) {
              if(cur->regmap[hr]==r+64) {
                cur->regmap[hr]=reg|64;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||j<hsn[CCREG]) {
              if(cur->regmap[hr]==r) {
                cur->regmap[hr]=reg|64;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
        }
      }
    }
  }
  for(j=10;j>=0;j--)
  {
    for(r=1;r<=MAXREG;r++)
    {
      if(hsn[r]==j) {
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r+64) {
            cur->regmap[hr]=reg|64;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r) {
            cur->regmap[hr]=reg|64;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
      }
    }
  }
  DebugMessage(M64MSG_ERROR, "This shouldn't happen");exit(1);
}

// Allocate a temporary register.  This is done without regard to
// dirty status or whether the register we request is on the unneeded list
// Note: This will only allocate one register, even if called multiple times
static void alloc_reg_temp(struct regstat *cur,int i,signed char reg)
{
  int r,hr;
  int preferred_reg = -1;

  // see if it's already allocated
  for(hr=0;hr<HOST_REGS;hr++)
  {
    if(hr!=EXCLUDE_REG&&cur->regmap[hr]==reg) return;
  }

  // Try to allocate any available register
  for(hr=HOST_REGS-1;hr>=0;hr--) {
    if(hr!=EXCLUDE_REG&&cur->regmap[hr]==-1) {
      cur->regmap[hr]=reg;
      cur->dirty&=~(1<<hr);
      cur->isconst&=~(1<<hr);
      return;
    }
  }

  // Find an unneeded register
  for(hr=HOST_REGS-1;hr>=0;hr--)
  {
    r=cur->regmap[hr];
    if(r>=0) {
      if(r<64) {
        if((cur->u>>r)&1) {
          if(i==0||((unneeded_reg[i-1]>>r)&1)) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
      }
      else
      {
        if((cur->uu>>(r&63))&1) {
          if(i==0||((unneeded_reg_upper[i-1]>>(r&63))&1)) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
      }
    }
  }

  // Ok, now we have to evict someone
  // Pick a register we hopefully won't need soon
  // TODO: we might want to follow unconditional jumps here
  // TODO: get rid of dupe code and make this into a function
  u_char hsn[MAXREG+1];
  memset(hsn,10,sizeof(hsn));
  int j;
  lsn(hsn,i,&preferred_reg);
  if(i>0) {
    // Don't evict the cycle count at entry points, otherwise the entry
    // stub will have to write it.
    if(bt[i]&&hsn[CCREG]>2) hsn[CCREG]=2;
    if(i>1&&hsn[CCREG]>2&&(itype[i-2]==RJUMP||itype[i-2]==UJUMP||itype[i-2]==CJUMP||itype[i-2]==SJUMP||itype[i-2]==FJUMP)) hsn[CCREG]=2;
    for(j=10;j>=3;j--)
    {
      for(r=1;r<=MAXREG;r++)
      {
        if(hsn[r]==j&&r!=rs1[i-1]&&r!=rs2[i-1]&&r!=rt1[i-1]&&r!=rt2[i-1]) {
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||hsn[CCREG]>2) {
              if(cur->regmap[hr]==r+64) {
                cur->regmap[hr]=reg;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
          for(hr=0;hr<HOST_REGS;hr++) {
            if(hr!=HOST_CCREG||hsn[CCREG]>2) {
              if(cur->regmap[hr]==r) {
                cur->regmap[hr]=reg;
                cur->dirty&=~(1<<hr);
                cur->isconst&=~(1<<hr);
                return;
              }
            }
          }
        }
      }
    }
  }
  for(j=10;j>=0;j--)
  {
    for(r=1;r<=MAXREG;r++)
    {
      if(hsn[r]==j) {
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r+64) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
        for(hr=0;hr<HOST_REGS;hr++) {
          if(cur->regmap[hr]==r) {
            cur->regmap[hr]=reg;
            cur->dirty&=~(1<<hr);
            cur->isconst&=~(1<<hr);
            return;
          }
        }
      }
    }
  }
  DebugMessage(M64MSG_ERROR, "This shouldn't happen");exit(1);
}
// Allocate a specific host register.
static void alloc_arm_reg(struct regstat *cur,int i,signed char reg,int hr)
{
  int n;
  int dirty=0;

  // see if it's already allocated (and dealloc it)
  for(n=0;n<HOST_REGS;n++)
  {
    if(n!=EXCLUDE_REG&&cur->regmap[n]==reg) {
      dirty=(cur->dirty>>n)&1;
      cur->regmap[n]=-1;
    }
  }

  cur->regmap[hr]=reg;
  cur->dirty&=~(1<<hr);
  cur->dirty|=dirty<<hr;
  cur->isconst&=~(1<<hr);
}

// Alloc cycle count into dedicated register
static void alloc_cc(struct regstat *cur,int i)
{
  alloc_arm_reg(cur,i,CCREG,HOST_CCREG);
}


/* ------------------------------------------------------------------------ */
/* Assembler (virtual register indices)                                     */
/* ------------------------------------------------------------------------ */

/* Flag model (DESIGN.md): compares set cr0 (signed) and cr1 (unsigned),
   test/record forms set cr0, carry chains use XER[CA]. Ordinary ALU ops,
   moves, loads and stores never touch CR or CA. */

static u_char *last_cmp_start, *last_cmp_end;
static int last_cmp_reg, last_cmp_imm;

static void emit_mov(int rs,int rt)
{
  assem_debug("mr %s,%s",regname[rt],regname[rs]);
  p_mr(PR(rt),PR(rs));
}

static void emit_add(int rs1,int rs2,int rt)
{
  assem_debug("add %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_add(PR(rt),PR(rs1),PR(rs2));
}

static void emit_adds(int rs1,int rs2,int rt)
{
  assem_debug("addc %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_addc(PR(rt),PR(rs1),PR(rs2));
}

static void emit_adc(int rs1,int rs2,int rt)
{
  assem_debug("adde %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_adde(PR(rt),PR(rs1),PR(rs2));
}

/* rt = rs1 - rs2 - !CA */
static void emit_sbc(int rs1,int rs2,int rt)
{
  assem_debug("subfe %s,%s,%s",regname[rt],regname[rs2],regname[rs1]);
  p_subfe(PR(rt),PR(rs2),PR(rs1));
}

static void emit_neg(int rs, int rt)
{
  assem_debug("neg %s,%s",regname[rt],regname[rs]);
  p_neg(PR(rt),PR(rs));
}

/* rt = 0 - rs, CA = (rs==0) */
static void emit_negs(int rs, int rt)
{
  assem_debug("subfic %s,%s,0",regname[rt],regname[rs]);
  p_subfic(PR(rt),PR(rs),0);
}

static void emit_sub(int rs1,int rs2,int rt)
{
  assem_debug("subf %s,%s,%s",regname[rt],regname[rs2],regname[rs1]);
  p_subf(PR(rt),PR(rs2),PR(rs1));
}

static void emit_subs(int rs1,int rs2,int rt)
{
  assem_debug("subfc %s,%s,%s",regname[rt],regname[rs2],regname[rs1]);
  p_subfc(PR(rt),PR(rs2),PR(rs1));
}

static void emit_zeroreg(int rt)
{
  assem_debug("li %s,0",regname[rt]);
  p_li(PR(rt),0);
}

static void emit_movimm(u_int imm,u_int rt)
{
  assem_debug("li %s,#%d",regname[rt],imm);
  p_movimm(PR(rt),imm);
}

static void emit_loadreg(int r, int hr)
{
  if((r&63)==0)
    emit_zeroreg(hr);
  else if(r==MMREG)
    emit_movimm(fp_memory_map>>2,hr);
  else {
    u_int offset = fp_regs+((r&63)<<3)+fp_half(r);
    if((r&63)==HIREG) offset=fp_hi+fp_half(r);
    if((r&63)==LOREG) offset=fp_lo+fp_half(r);
    if(r==CCREG) offset=fp_cycle_count;
    if(r==CSREG) offset=fp_cp0_regs(CP0_STATUS_REG);
    if(r==FSREG) offset=fp_fcr31;
    if(r==INVCP) offset=fp_invc_ptr;
    if(r==ROREG) offset=fp_ram_offset;
    assert(offset<32768);
    assem_debug("lwz %s,fp+%d",regname[hr],offset);
    p_lwz(PR(hr),offset,PR(FP));
  }
}
static void emit_storereg(int r, int hr)
{
  u_int offset = fp_regs+((r&63)<<3)+fp_half(r);
  if((r&63)==HIREG) offset=fp_hi+fp_half(r);
  if((r&63)==LOREG) offset=fp_lo+fp_half(r);
  if(r==CCREG) offset=fp_cycle_count;
  if(r==FSREG) offset=fp_fcr31;
  assert((r&63)!=CSREG);
  assert((r&63)!=0);
  assert((r&63)<=CCREG);
  assert(offset<32768);
  assem_debug("stw %s,fp+%d",regname[hr],offset);
  p_stw(PR(hr),offset,PR(FP));
}

static void emit_test(int rs, int rt)
{
  assem_debug("and. r0,%s,%s",regname[rs],regname[rt]);
  p_and_(R0,PR(rs),PR(rt));
}

static void emit_testimm(int rs,int imm)
{
  assem_debug("test %s,#%x",regname[rs],imm);
  u_int u=(u_int)imm;
  if((u&0xffff0000u)==0) p_andi_(R0,PR(rs),u);
  else if((u&0xffff)==0) p_andis_(R0,PR(rs),u>>16);
  else {
    p_movimm(R0,u);
    p_and_(R0,PR(rs),R0);
  }
}

static void emit_not(int rs,int rt)
{
  assem_debug("not %s,%s",regname[rt],regname[rs]);
  p_nor(PR(rt),PR(rs),PR(rs));
}

static void emit_and(u_int rs1,u_int rs2,u_int rt)
{
  assem_debug("and %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_and(PR(rt),PR(rs1),PR(rs2));
}

static void emit_or(u_int rs1,u_int rs2,u_int rt)
{
  assem_debug("or %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_or(PR(rt),PR(rs1),PR(rs2));
}

static void emit_xor(u_int rs1,u_int rs2,u_int rt)
{
  assem_debug("xor %s,%s,%s",regname[rt],regname[rs1],regname[rs2]);
  p_xor(PR(rt),PR(rs1),PR(rs2));
}

static void p_addimm(u_int rt,u_int rs,int imm)
{
  assert(rs!=0);
  if(imm==0) { p_mr(rt,rs); return; }
  if(imm>=-32768&&imm<32768) { p_addi(rt,rs,imm); return; }
  int hi=(imm+0x8000)>>16;
  int lo=imm-(hi<<16);
  assert(rt!=0);
  p_addis(rt,rs,hi);
  if(lo) p_addi(rt,rt,lo);
}

static void emit_addimm(u_int rs,int imm,u_int rt)
{
  assem_debug("addi %s,%s,#%d",regname[rt],regname[rs],imm);
  p_addimm(PR(rt),PR(rs),imm);
}

static void emit_addimm_and_set_flags(int imm,int rt)
{
  emit_addimm(rt,imm,rt);
  assem_debug("cmpwi %s,0",regname[rt]);
  p_cmpwi(0,PR(rt),0);
}

static void emit_addnop(u_int r)
{
  assem_debug("nop");
  output_w32(PPC_NOP);
}

/* rt = rs + imm + CA */
static void emit_adcimm(u_int rs,int imm,u_int rt)
{
  assem_debug("adde %s,%s,#%d",regname[rt],regname[rs],imm);
  if(imm==0) p_addze(PR(rt),PR(rs));
  else if(imm==-1) p_addme(PR(rt),PR(rs));
  else { p_movimm(R0,imm); p_adde(PR(rt),PR(rs),R0); }
}

/* rt = imm - rs - !CA */
static void emit_rscimm(int rs,int imm,u_int rt)
{
  assem_debug("subfe %s,%s,#%d",regname[rt],regname[rs],imm);
  if(imm==0) p_subfze(PR(rt),PR(rs));
  else if(imm==-1) p_subfme(PR(rt),PR(rs));
  else { p_movimm(R0,imm); p_subfe(PR(rt),PR(rs),R0); }
}

static void emit_addimm64_32(int rsh,int rsl,int imm,int rth,int rtl)
{
  assem_debug("add64 %s:%s,%s:%s,#%d",regname[rth],regname[rtl],regname[rsh],regname[rsl],imm);
  if(imm==0) {
    if(rsl!=rtl) {
      assert(rsh!=rth);
      emit_mov(rsl,rtl);
      emit_mov(rsh,rth);
    }
    return;
  }
  if(imm>=-32768&&imm<32768) p_addic(PR(rtl),PR(rsl),imm);
  else { p_movimm(R0,imm); p_addc(PR(rtl),PR(rsl),R0); }
  if(imm>0) p_addze(PR(rth),PR(rsh));
  else p_addme(PR(rth),PR(rsh));
}

/* Find MB/ME for rlwinm if imm is a (possibly wrapping) run of ones */
static int ppc_mask(u_int m,u_int *mb,u_int *me)
{
  if(m==0||m==0xffffffffu) return 0;
  int wrap=(m&1)&&(m>>31);
  u_int x=wrap?~m:m;
  int lsb=__builtin_ctz(x);
  u_int t=x>>lsb;
  if(t&(t+1)) return 0;
  int width=__builtin_popcount(x);
  u_int xme=31-lsb, xmb=xme-width+1;   /* IBM bit numbering */
  if(!wrap) { *mb=xmb; *me=xme; }
  else { *mb=(xme+1)&31; *me=(xmb-1)&31; }
  return 1;
}

static void p_andimm(u_int rt,u_int rs,u_int imm)
{
  u_int mb,me;
  if(imm==0) p_li(rt,0);
  else if(imm==0xffffffffu) p_mr(rt,rs);
  else if(ppc_mask(imm,&mb,&me)) p_rlwinm(rt,rs,0,mb,me);
  else { assert(rs!=0); p_movimm(R0,imm); p_and(rt,rs,R0); }
}

static void emit_andimm(int rs,int imm,int rt)
{
  assem_debug("andi %s,%s,#%x",regname[rt],regname[rs],imm);
  p_andimm(PR(rt),PR(rs),(u_int)imm);
}

static void emit_orimm(int rs,int imm,int rt)
{
  assem_debug("ori %s,%s,#%x",regname[rt],regname[rs],imm);
  u_int u=(u_int)imm;
  if(u==0) { emit_mov(rs,rt); return; }
  u_int s=PR(rs);
  if(u&0xffff) { p_ori(PR(rt),s,u&0xffff); s=PR(rt); }
  if(u>>16) p_oris(PR(rt),s,u>>16);
}

static void emit_xorimm(int rs,int imm,int rt)
{
  assem_debug("xori %s,%s,#%x",regname[rt],regname[rs],imm);
  u_int u=(u_int)imm;
  if(u==0) { emit_mov(rs,rt); return; }
  u_int s=PR(rs);
  if(u&0xffff) { p_xori(PR(rt),s,u&0xffff); s=PR(rt); }
  if(u>>16) p_xoris(PR(rt),s,u>>16);
}

static void emit_shlimm(int rs,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("slwi %s,%s,%d",regname[rt],regname[rs],imm);
  p_slwi(PR(rt),PR(rs),imm);
}

static void emit_shrimm(int rs,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("srwi %s,%s,%d",regname[rt],regname[rs],imm);
  p_srwi(PR(rt),PR(rs),imm);
}

static void emit_sarimm(int rs,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("srawi %s,%s,%d",regname[rt],regname[rs],imm);
  p_srawi(PR(rt),PR(rs),imm);
}

static void emit_rorimm(int rs,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("rotrwi %s,%s,%d",regname[rt],regname[rs],imm);
  p_rlwinm(PR(rt),PR(rs),32-imm,0,31);
}

/* rt = (rs << imm) | (rs2 >> (32-imm)) */
static void emit_shldimm(int rs,int rs2,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("shld %s,%s,%s,%d",regname[rt],regname[rs],regname[rs2],imm);
  p_slwi(R0,PR(rs),imm);
  p_rlwimi(R0,PR(rs2),imm,32-imm,31);
  p_mr(PR(rt),R0);
}

/* rt = (rs >> imm) | (rs2 << (32-imm)) */
static void emit_shrdimm(int rs,int rs2,u_int imm,int rt)
{
  assert(imm>0);
  assert(imm<32);
  assem_debug("shrd %s,%s,%s,%d",regname[rt],regname[rs],regname[rs2],imm);
  p_srwi(R0,PR(rs),imm);
  p_rlwimi(R0,PR(rs2),32-imm,0,imm-1);
  p_mr(PR(rt),R0);
}

static void emit_cmpimm(int rs,int imm)
{
  assem_debug("cmp %s,#%d",regname[rs],imm);
  last_cmp_start=out;
  last_cmp_reg=rs;
  last_cmp_imm=imm;
  if(imm>=0&&imm<32768) {
    p_cmpwi(0,PR(rs),imm);
    p_cmplwi(1,PR(rs),imm);
  }else{
    p_movimm(R0,imm);
    p_cmpw(0,PR(rs),R0);
    p_cmplw(1,PR(rs),R0);
  }
  last_cmp_end=out;
}

static void emit_cmp(int rs,int rt)
{
  assem_debug("cmp %s,%s",regname[rs],regname[rt]);
  p_cmpw(0,PR(rs),PR(rt));
  p_cmplw(1,PR(rs),PR(rt));
}

/* conditional moves: skip the move if the condition is false */
static void emit_cmovne_reg(int rs,int rt)
{
  assem_debug("movne %s,%s",regname[rt],regname[rs]);
  p_bc(BO_TRUE,CR0_EQ,8);
  p_mr(PR(rt),PR(rs));
  if(PR(rt)==PR(rs)) output_w32(PPC_NOP);
}
static void emit_cmovl_reg(int rs,int rt)
{
  assem_debug("movlt %s,%s",regname[rt],regname[rs]);
  p_bc(BO_FALSE,CR0_LT,8);
  p_mr(PR(rt),PR(rs));
  if(PR(rt)==PR(rs)) output_w32(PPC_NOP);
}
static void emit_cmovs_reg(int rs,int rt)
{
  assem_debug("movmi %s,%s",regname[rt],regname[rs]);
  p_bc(BO_FALSE,CR0_LT,8);
  p_mr(PR(rt),PR(rs));
  if(PR(rt)==PR(rs)) output_w32(PPC_NOP);
}
static void emit_cmovs_imm(int imm,int rt)
{
  assem_debug("movmi %s,#%d",regname[rt],imm);
  assert(imm>=-32768&&imm<32768);
  p_bc(BO_FALSE,CR0_LT,8);
  p_li(PR(rt),imm);
}

/* rt = CR bit 'bit' (0/1), via mfcr */
static void p_crbit(u_int rt,u_int bit)
{
  p_mfcr(R0);
  p_rlwinm(rt,R0,(bit+1)&31,31,31);
}

static void emit_slti32(int rs,int imm,int rt)
{
  if(imm>=-32768&&imm<32768) p_cmpwi(7,PR(rs),imm);
  else { p_movimm(R0,imm); p_cmpw(7,PR(rs),R0); }
  p_crbit(PR(rt),CR7_LT);
}
static void emit_sltiu32(int rs,int imm,int rt)
{
  if(imm>=0&&imm<65536) p_cmplwi(7,PR(rs),imm);
  else { p_movimm(R0,imm); p_cmplw(7,PR(rs),R0); }
  p_crbit(PR(rt),CR7_LT);
}
/* 64-bit compare of (h1:l1) with (h2:l2) as register or constant halves:
   cr6.lt = hi less (cr7) | (hi equal & lo less unsigned (cr6)) */
static void emit_slt64_tail(u_int rt)
{
  p_crand(CR6_LT,CR6_LT,CR7_EQ);
  p_cror(CR6_LT,CR6_LT,CR7_LT);
  p_crbit(rt,CR6_LT);
}
static void emit_cmp_hi_imm(int sign,u_int rsh,int hi)
{
  if(sign) p_cmpwi(7,rsh,hi);
  else if(hi==0) p_cmplwi(7,rsh,0);
  else { p_li(R0,hi); p_cmplw(7,rsh,R0); }
}
static void emit_cmpl_lo_imm(u_int rsl,int imm)
{
  if(imm>=0&&imm<65536) p_cmplwi(6,rsl,imm);
  else { p_movimm(R0,imm); p_cmplw(6,rsl,R0); }
}
static void emit_slti64_32(int rsh,int rsl,int imm,int rt)
{
  assem_debug("slti64 %s,%s:%s,#%d",regname[rt],regname[rsh],regname[rsl],imm);
  emit_cmp_hi_imm(1,PR(rsh),imm<0?-1:0);
  emit_cmpl_lo_imm(PR(rsl),imm);
  emit_slt64_tail(PR(rt));
}
static void emit_sltiu64_32(int rsh,int rsl,int imm,int rt)
{
  assem_debug("sltiu64 %s,%s:%s,#%d",regname[rt],regname[rsh],regname[rsl],imm);
  emit_cmp_hi_imm(0,PR(rsh),imm<0?-1:0);
  emit_cmpl_lo_imm(PR(rsl),imm);
  emit_slt64_tail(PR(rt));
}

/* rt = (rs > 0) */
static void emit_set_gz32(int rs, int rt)
{
  assem_debug("set_gz32 %s,%s",regname[rt],regname[rs]);
  p_neg(R0,PR(rs));
  p_andc(R0,R0,PR(rs));
  p_srwi(PR(rt),R0,31);
}
/* rt = (rs != 0) */
static void emit_set_nz32(int rs, int rt)
{
  assem_debug("set_nz32 %s,%s",regname[rt],regname[rs]);
  p_addic(R0,PR(rs),-1);
  p_subfe(PR(rt),R0,PR(rs));
}
/* rt = ((int64)(rsh:rsl) > 0) */
static void emit_set_gz64_32(int rsh, int rsl, int rt)
{
  assem_debug("set_gz64 %s,%s:%s",regname[rt],regname[rsh],regname[rsl]);
  p_li(R0,1);
  p_cmpwi(0,PR(rsh),0);
  p_bc(BO_TRUE,CR0_GT,20);   /* -> mr */
  p_bc(BO_TRUE,CR0_LT,12);   /* -> li 0 */
  p_cmpwi(0,PR(rsl),0);
  p_bc(BO_FALSE,CR0_EQ,8);   /* -> mr */
  p_li(R0,0);
  p_mr(PR(rt),R0);
}
static void emit_set_nz64_32(int rsh, int rsl, int rt)
{
  assem_debug("set_nz64 %s,%s:%s",regname[rt],regname[rsh],regname[rsl]);
  p_or(R0,PR(rsh),PR(rsl));
  p_addic(PR(rt),R0,-1);
  p_subfe(PR(rt),PR(rt),R0);
}
static void emit_set_if_less32(int rs1, int rs2, int rt)
{
  p_cmpw(7,PR(rs1),PR(rs2));
  p_crbit(PR(rt),CR7_LT);
}
static void emit_set_if_carry32(int rs1, int rs2, int rt)
{
  p_cmplw(7,PR(rs1),PR(rs2));
  p_crbit(PR(rt),CR7_LT);
}
static void emit_set_if_less64_32(int u1, int l1, int u2, int l2, int rt)
{
  p_cmpw(7,PR(u1),PR(u2));
  p_cmplw(6,PR(l1),PR(l2));
  emit_slt64_tail(PR(rt));
}
static void emit_set_if_carry64_32(int u1, int l1, int u2, int l2, int rt)
{
  p_cmplw(7,PR(u1),PR(u2));
  p_cmplw(6,PR(l1),PR(l2));
  emit_slt64_tail(PR(rt));
}

static void emit_call(intptr_t a)
{
  assem_debug("call %x",(u_int)a);
  p_call((uintptr_t)a);
}
static void emit_jmp(intptr_t a)
{
  assem_debug("b %x",(u_int)a);
  p_jump((uintptr_t)a);
}
/* long conditional jump: skip the 'b' if the condition is false */
static void emit_jcond(intptr_t a,u_int bo_skip,u_int bi)
{
  p_bc(bo_skip,bi,8);
  output_w32(genb((intptr_t)out,a));
}
static void emit_jne(intptr_t a) { assem_debug("bne %x",(u_int)a); emit_jcond(a,BO_TRUE,CR0_EQ); }
static void emit_jeq(intptr_t a) { assem_debug("beq %x",(u_int)a); emit_jcond(a,BO_FALSE,CR0_EQ); }
static void emit_js(intptr_t a)  { assem_debug("bmi %x",(u_int)a); emit_jcond(a,BO_FALSE,CR0_LT); }
static void emit_jns(intptr_t a) { assem_debug("bpl %x",(u_int)a); emit_jcond(a,BO_TRUE,CR0_LT); }
static void emit_jl(intptr_t a)  { assem_debug("blt %x",(u_int)a); emit_jcond(a,BO_FALSE,CR0_LT); }
static void emit_jge(intptr_t a) { assem_debug("bge %x",(u_int)a); emit_jcond(a,BO_TRUE,CR0_LT); }
static void emit_jb(intptr_t a)  { assem_debug("blo %x",(u_int)a); emit_jcond(a,BO_FALSE,CR1_LT); }
static void emit_jae(intptr_t a) { assem_debug("bhs %x",(u_int)a); emit_jcond(a,BO_TRUE,CR1_LT); }

/* Only used right after emit_cmpimm(addr,0x800000) as 'address not in
   RDRAM'. rs-imm overflows iff rs <s INT_MIN+imm, so the compare is
   redone against INT_MIN+imm and 'no overflow' becomes 'greater/equal'. */
static void emit_jno(intptr_t a)
{
  assert(out==last_cmp_end);
  assert(last_cmp_imm>0);
  u_char *end=last_cmp_end;
  out=last_cmp_start;
  int rs=last_cmp_reg;
  int imm=(int)(0x80000000u+(u_int)last_cmp_imm);
  assem_debug("(jno) cmp %s,#%x",regname[rs],imm);
  p_movimm(R0,imm);
  p_cmpw(0,PR(rs),R0);
  while(out<end) output_w32(PPC_NOP);
  assert(out==end);
  assem_debug("bge %x",(u_int)a);
  emit_jcond(a,BO_TRUE,CR0_LT);
}

static void emit_readword_indexed(int offset, int rs, int rt)
{
  assert(offset>=-32768&&offset<32768);
  assem_debug("lwz %s,%d(%s)",regname[rt],offset,regname[rs]);
  p_lwz(PR(rt),offset,PR(rs));
}
static void emit_readword_dualindexedx4(int rs1, int rs2, int rt)
{
  assem_debug("lwzx %s,%s,%s<<2",regname[rt],regname[rs1],regname[rs2]);
  p_slwi(R0,PR(rs2),2);
  p_lwzx(PR(rt),PR(rs1),R0);
}

/* Effective address rs+(map<<2)+addr. Returns the base register and sets
   *disp; if it returns 0 the access must use the indexed form with r0. */
static u_int tlb_base(int addr,int rs,int map,int tmp,int *disp)
{
  p_slwi(R0,PR(map),2);
  if(addr==0) { *disp=0; return 0; }
  assert(addr>=-32768&&addr<32768);
  p_add(PR(tmp),PR(rs),R0);
  *disp=addr;
  return PR(tmp);
}

static void emit_readword_indexed_tlb(int addr, int rs, int map, int rt)
{
  if(map<0) emit_readword_indexed(addr, rs, rt);
  else {
    int d; u_int b=tlb_base(addr,rs,map,rt,&d);
    if(b) p_lwz(PR(rt),d,b); else p_lwzx(PR(rt),PR(rs),R0);
  }
}
static void emit_readdword_indexed_tlb(int addr, int rs, int map, int rh, int rl)
{
  if(map<0) {
    if(rh>=0) emit_readword_indexed(addr, rs, rh);
    emit_readword_indexed(addr+4, rs, rl);
  }else{
    assert(rh!=rs);
    p_slwi(R0,PR(map),2);
    p_add(PR(HOST_TEMPREG),PR(rs),R0);
    if(rh>=0) p_lwz(PR(rh),addr,PR(HOST_TEMPREG));
    p_lwz(PR(rl),addr+4,PR(HOST_TEMPREG));
  }
}
static void emit_movsbl_indexed_tlb(int addr, int rs, int map, int rt)
{
  if(map<0) p_lbz(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,rt,&d);
    if(b) p_lbz(PR(rt),d,b); else p_lbzx(PR(rt),PR(rs),R0);
  }
  p_extsb(PR(rt),PR(rt));
}
static void emit_movswl_indexed_tlb(int addr, int rs, int map, int rt)
{
  if(map<0) p_lha(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,rt,&d);
    if(b) p_lha(PR(rt),d,b); else p_lhax(PR(rt),PR(rs),R0);
  }
}
static void emit_movzbl_indexed_tlb(int addr, int rs, int map, int rt)
{
  if(map<0) p_lbz(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,rt,&d);
    if(b) p_lbz(PR(rt),d,b); else p_lbzx(PR(rt),PR(rs),R0);
  }
}
static void emit_movzwl_indexed_tlb(int addr, int rs, int map, int rt)
{
  if(map<0) p_lhz(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,rt,&d);
    if(b) p_lhz(PR(rt),d,b); else p_lhzx(PR(rt),PR(rs),R0);
  }
}

static u_int fp_offset(intptr_t addr)
{
  intptr_t offset = addr-(intptr_t)&g_dev.r4300.new_dynarec_hot_state;
  assert(offset>=0&&offset<32768);
  return (u_int)offset;
}
static void emit_readword(intptr_t addr, int rt)
{
  u_int offset=fp_offset(addr);
  assem_debug("lwz %s,fp+%d",regname[rt],offset);
  p_lwz(PR(rt),offset,PR(FP));
}
static void emit_readptr(intptr_t addr, int rt)
{
  emit_readword(addr,rt);
}
static void emit_movsbl(intptr_t addr, int rt)
{
  u_int offset=fp_offset(addr);
  p_lbz(PR(rt),offset,PR(FP));
  p_extsb(PR(rt),PR(rt));
}
static void emit_movswl(intptr_t addr, int rt)
{
  p_lha(PR(rt),fp_offset(addr),PR(FP));
}
static void emit_movzbl(intptr_t addr, int rt)
{
  p_lbz(PR(rt),fp_offset(addr),PR(FP));
}
static void emit_movzwl(intptr_t addr, int rt)
{
  p_lhz(PR(rt),fp_offset(addr),PR(FP));
}

static void emit_writeword_indexed(int rt, int offset, int rs)
{
  assert(offset>=-32768&&offset<32768);
  assem_debug("stw %s,%d(%s)",regname[rt],offset,regname[rs]);
  p_stw(PR(rt),offset,PR(rs));
}
static void emit_writeword_indexed_tlb(int rt, int addr, int rs, int map)
{
  if(map<0) emit_writeword_indexed(rt, addr, rs);
  else {
    int d; u_int b=tlb_base(addr,rs,map,HOST_TEMPREG,&d);
    if(b) p_stw(PR(rt),d,b); else p_stwx(PR(rt),PR(rs),R0);
  }
}
static void emit_writedword_indexed_tlb(int rh, int rl, int addr, int rs, int map)
{
  assert(rh>=0);
  if(map<0) {
    emit_writeword_indexed(rh, addr, rs);
    emit_writeword_indexed(rl, addr+4, rs);
  }else{
    p_slwi(R0,PR(map),2);
    p_add(PR(HOST_TEMPREG),PR(rs),R0);
    p_stw(PR(rh),addr,PR(HOST_TEMPREG));
    p_stw(PR(rl),addr+4,PR(HOST_TEMPREG));
  }
}
static void emit_writehword_indexed_tlb(int rt, int addr, int rs, int map)
{
  if(map<0) p_sth(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,HOST_TEMPREG,&d);
    if(b) p_sth(PR(rt),d,b); else p_sthx(PR(rt),PR(rs),R0);
  }
}
static void emit_writebyte_indexed_tlb(int rt, int addr, int rs, int map)
{
  if(map<0) p_stb(PR(rt),addr,PR(rs));
  else {
    int d; u_int b=tlb_base(addr,rs,map,HOST_TEMPREG,&d);
    if(b) p_stb(PR(rt),d,b); else p_stbx(PR(rt),PR(rs),R0);
  }
}
static void emit_writeword(int rt, intptr_t addr)
{
  if(rt<0) return;
  u_int offset=fp_offset(addr);
  assem_debug("stw %s,fp+%d",regname[rt],offset);
  p_stw(PR(rt),offset,PR(FP));
}

static void emit_mov2imm_compact(int imm1,u_int rt1,int imm2,u_int rt2)
{
  emit_movimm(imm1,rt1);
  emit_movimm(imm2,rt2);
}

/* special case for checking pending_exception */
static void emit_cmpmem_imm(intptr_t addr, int imm)
{
  assert(imm==0);
  p_lwz(R0,fp_offset(addr),PR(FP));
  p_cmpwi(0,R0,0);
}

/* special case for checking invalid_code: cr0 = cmp(base[r>>12], imm) */
static void emit_cmpmem_indexedsr12_reg(int base,int r,int imm)
{
  assert(imm<128&&imm>=0);
  assem_debug("lbzx r0,%s,%s>>12; cmpwi r0,%d",regname[base],regname[r],imm);
  p_srwi(R0,PR(r),12);
  p_lbzx(R0,PR(base),R0);
  p_cmpwi(0,R0,imm);
}

/* rt = rs1 + (rs2>>12) (tlb mapping) */
static void emit_addsr12(int rs1,int rs2,int rt)
{
  p_srwi(R0,PR(rs2),12);
  p_add(PR(rt),PR(rs1),R0);
}

static void emit_addsl2(int rs1,int rs2,int rt)
{
  p_slwi(R0,PR(rs2),2);
  p_add(PR(rt),PR(rs1),R0);
}

/* Save registers before function call */
static void save_regs(u_int reglist)
{
  int hr;
  reglist&=CALLER_SAVED_REGS;
  for(hr=0;hr<10;hr++)
    if(reglist&(1<<hr)) p_stw(PR(hr),hr*4,PR(FP));
}
/* Restore registers after function call */
static void restore_regs(u_int reglist)
{
  int hr;
  reglist&=CALLER_SAVED_REGS;
  for(hr=0;hr<10;hr++)
    if(reglist&(1<<hr)) p_lwz(PR(hr),hr*4,PR(FP));
}

/* ------------------------------------------------------------------------ */
/* Stubs                                                                    */
/* ------------------------------------------------------------------------ */

static void emit_extjump2(intptr_t addr, int target, intptr_t linker)
{
  u_int *ptr=branch_slot(addr);
  assert(is_b(*ptr));
  p_movimm_fixed(PR(ARG2_REG),(u_int)target);
  p_movimm_fixed(PR(ARG1_REG),(u_int)(uintptr_t)ptr);
  emit_jmp(linker);
}

static void do_invstub(int n)
{
  u_int reglist=stubs[n][3];
  set_jump_target(stubs[n][1],(intptr_t)out);
  save_regs(reglist);
  if(stubs[n][4]!=0) emit_mov(stubs[n][4],0);
  emit_call((intptr_t)&invalidate_addr);
  restore_regs(reglist);
  emit_jmp(stubs[n][2]); // return address
}

static intptr_t do_dirty_stub(int i, struct ll_entry * head)
{
  assem_debug("do_dirty_stub %x",head->vaddr);
  p_movimm_fixed(PR(ARG1_REG),(u_int)(uintptr_t)head);
  emit_call((intptr_t)verify_code);
  intptr_t entry=(intptr_t)out;
  load_regs_entry(i);
  if(entry==(intptr_t)out) entry=instr_addr[i];
  emit_jmp(instr_addr[i]);
  return entry;
}

static void do_dirty_stub_ds(struct ll_entry * head)
{
  assem_debug("do_dirty_stub_ds %x",head->vaddr);
  p_movimm_fixed(PR(ARG1_REG),(u_int)(uintptr_t)head);
  emit_call((intptr_t)verify_code);
}

/* TLB */

static int do_tlb_r(int s,int ar,int map,int cache,int x,int c,u_int addr)
{
  if(c) {
    if((signed int)addr>=(signed int)0xC0000000) {
      // address_generation already loaded the const
      emit_readword_dualindexedx4(FP,map,map);
    }
    else
      return -1; // No mapping
  }
  else {
    assert(s!=map);
    if(cache>=0) {
      // Use cached offset to memory map
      emit_addsr12(cache,s,map);
    }else{
      emit_movimm(fp_memory_map>>2,map);
      emit_addsr12(map,s,map);
    }
    emit_readword_dualindexedx4(FP,map,map);
  }
  return map;
}
static int do_tlb_r_branch(int map, int c, u_int addr, intptr_t *jaddr)
{
  if(!c||(signed int)addr>=(signed int)0xC0000000) {
    emit_test(map,map);
    *jaddr=(intptr_t)out;
    emit_js(0);
  }
  return map;
}

static int do_tlb_w(int s,int ar,int map,int cache,int x,int c,u_int addr)
{
  if(c) {
    if(addr<0x80800000||addr>=0xC0000000) {
      // address_generation already loaded the const
      emit_readword_dualindexedx4(FP,map,map);
    }
    else
      return -1; // No mapping
  }
  else {
    assert(s!=map);
    if(cache>=0) {
      // Use cached offset to memory map
      emit_addsr12(cache,s,map);
    }else{
      emit_movimm(fp_memory_map>>2,map);
      emit_addsr12(map,s,map);
    }
    emit_readword_dualindexedx4(FP,map,map);
  }
  return map;
}
static void do_tlb_w_branch(int map, int c, u_int addr, intptr_t *jaddr)
{
  if(!c||addr<0x80800000||addr>=0xC0000000) {
    emit_testimm(map,0x40000000);
    *jaddr=(intptr_t)out;
    emit_jne(0);
  }
}

// Generate the address of the memory_map entry, relative to dynarec_local
static void generate_map_const(u_int addr,int reg) {
  emit_movimm((addr>>12)+(fp_memory_map>>2),reg);
}

/* The FPU is emulated by the C helpers of fpu.h, which set the host
   rounding mode themselves (set_rounding()). */
static void set_rounding_mode(int s,int temp)
{
  (void)s; (void)temp;
}

/* ------------------------------------------------------------------------ */
/* Special assem                                                            */
/* ------------------------------------------------------------------------ */

/* PowerPC slw/srw/sraw use 6 bits of the shift amount (32..63 -> 0 or sign
   fill), which gives branch-free 64-bit shifts. n = shift&63 in r30. */
static void shift_assemble_ppc(int i,struct regstat *i_regs)
{
  if(rt1[i]) {
    if(opcode2[i]<=0x07) // SLLV/SRLV/SRAV
    {
      signed char s,t,shift;
      t=get_reg(i_regs->regmap,rt1[i]);
      s=get_reg(i_regs->regmap,rs1[i]);
      shift=get_reg(i_regs->regmap,rs2[i]);
      if(t>=0){
        if(rs1[i]==0)
        {
          emit_zeroreg(t);
        }
        else if(rs2[i]==0)
        {
          assert(s>=0);
          if(s!=t) emit_mov(s,t);
        }
        else
        {
          p_rlwinm(R0,PR(shift),0,27,31);
          if(opcode2[i]==4) p_slw(PR(t),PR(s),R0);  // SLLV
          if(opcode2[i]==6) p_srw(PR(t),PR(s),R0);  // SRLV
          if(opcode2[i]==7) p_sraw(PR(t),PR(s),R0); // SRAV
        }
      }
    } else { // DSLLV/DSRLV/DSRAV
      signed char sh,sl,th,tl,shift;
      th=get_reg(i_regs->regmap,rt1[i]|64);
      tl=get_reg(i_regs->regmap,rt1[i]);
      sh=get_reg(i_regs->regmap,rs1[i]|64);
      sl=get_reg(i_regs->regmap,rs1[i]);
      shift=get_reg(i_regs->regmap,rs2[i]);
      if(tl>=0){
        if(rs1[i]==0)
        {
          emit_zeroreg(tl);
          if(th>=0) emit_zeroreg(th);
        }
        else if(rs2[i]==0)
        {
          assert(sl>=0);
          if(sl!=tl) emit_mov(sl,tl);
          if(th>=0&&sh!=th) emit_mov(sh,th);
        }
        else
        {
          u_int n=PR(HOST_TEMPREG);
          assert(sl>=0);
          assert(sh>=0);
          p_rlwinm(n,PR(shift),0,26,31);
          if(opcode2[i]==0x14) // DSLLV
          {
            if(th>=0) {
              assert(th!=sl);
              p_slw(PR(th),PR(sh),n);
              p_subfic(R0,n,32);
              p_srw(R0,PR(sl),R0);
              p_or(PR(th),PR(th),R0);
              p_addic(R0,n,-32);
              p_slw(R0,PR(sl),R0);
              p_or(PR(th),PR(th),R0);
            }
            p_slw(PR(tl),PR(sl),n);
          }
          if(opcode2[i]==0x16) // DSRLV
          {
            assert(tl!=sh);
            p_srw(PR(tl),PR(sl),n);
            p_subfic(R0,n,32);
            p_slw(R0,PR(sh),R0);
            p_or(PR(tl),PR(tl),R0);
            p_addic(R0,n,-32);
            p_srw(R0,PR(sh),R0);
            p_or(PR(tl),PR(tl),R0);
            if(th>=0) p_srw(PR(th),PR(sh),n);
          }
          if(opcode2[i]==0x17) // DSRAV
          {
            assert(tl!=sh);
            p_srw(PR(tl),PR(sl),n);
            p_subfic(R0,n,32);
            p_slw(R0,PR(sh),R0);
            p_or(PR(tl),PR(tl),R0);
            p_addic(R0,n,-32);              // n-32
            p_cmpwi(7,R0,0);
            p_sraw(R0,PR(sh),R0);
            p_bc(BO_FALSE,CR7_GT,8);        // n<=32: keep
            p_mr(PR(tl),R0);
            if(th>=0) p_sraw(PR(th),PR(sh),n);
          }
        }
      }
    }
  }
}
#define shift_assemble shift_assemble_ppc

static void loadlr_assemble_ppc(int i,struct regstat *i_regs)
{
  signed char s,th,tl,temp,temp2,temp2h,addr,map=-1,cache=-1;
  int offset,type=0,memtarget=0,c=0;
  intptr_t jaddr=0;
  u_int hr,reglist=0;
  th=get_reg(i_regs->regmap,rt1[i]|64);
  tl=get_reg(i_regs->regmap,rt1[i]);
  s=get_reg(i_regs->regmap,rs1[i]);
  temp=get_reg(i_regs->regmap,-1);
  temp2=get_reg(i_regs->regmap,FTEMP);
  temp2h=get_reg(i_regs->regmap,FTEMP|64);
  addr=get_reg(i_regs->regmap,AGEN1+(i&1));
  assert(addr<0);
  assert(temp>=0);
  assert(temp2>=0);
  offset=imm[i];

  for(hr=0;hr<HOST_REGS;hr++) {
    if(i_regs->regmap[hr]>=0) reglist|=1<<hr;
  }
  reglist|=1<<temp;
  if(s>=0) {
    c=(i_regs->wasconst>>s)&1;
    memtarget=c&&((signed int)(constmap[i][s]+offset))<(signed int)0x80800000;
    if(c&&using_tlb&&((signed int)(constmap[i][s]+offset))>=(signed int)0xC0000000) memtarget=1;
  }
  if(offset||s<0||c) addr=temp2;
  else addr=s;
  int dummy=(rt1[i]==0)||(tl!=get_reg(i_regs->regmap,rt1[i])); // ignore loads to r0 and unneeded reg

  switch(opcode[i]) {
    case 0x22: type=LOADWL_STUB; break;
    case 0x26: type=LOADWR_STUB; break;
    case 0x1A: type=LOADDL_STUB; break;
    case 0x1B: type=LOADDR_STUB; break;
  }

#ifndef INTERPRET_LOADLR
  if(!using_tlb) {
    if(!c) {
      emit_cmpimm(addr,0x800000);
      jaddr=(intptr_t)out;
      emit_jno(0);
    }
    #ifdef RAM_OFFSET
    if(!c&&!dummy) {
      map=get_reg(i_regs->regmap,ROREG);
      if(map<0) emit_loadreg(ROREG,map=HOST_TEMPREG);
    }
    #endif
  }else{ // using tlb
    map=get_reg(i_regs->regmap,TLREG);
    cache=get_reg(i_regs->regmap,MMREG);
    assert(map>=0);
    reglist&=~(1<<map);
    map=do_tlb_r(addr,temp2,map,cache,0,c,constmap[i][s]+offset);
    do_tlb_r_branch(map,c,constmap[i][s]+offset,&jaddr);
  }
  if((!c||memtarget)&&!dummy) {
    if(opcode[i]==0x22||opcode[i]==0x26) { // LWL/LWR
      assert(tl>=0);
      if(!c) {
        p_rlwinm(PR(temp),PR(addr),3,27,28);        // (addr&3)*8
        p_rlwinm(PR(temp2),PR(addr),0,0,29);        // addr&~3
        emit_readword_indexed_tlb(0,temp2,map,temp2);
        if (opcode[i]==0x26) p_xori(PR(temp),PR(temp),24); // LWR
        p_li(R0,-1);
        if (opcode[i]==0x26) {
          p_srw(PR(temp2),PR(temp2),PR(temp));
          p_srw(R0,R0,PR(temp));
        }else{
          p_slw(PR(temp2),PR(temp2),PR(temp));
          p_slw(R0,R0,PR(temp));
        }
        p_andc(PR(tl),PR(tl),R0);
        p_or(PR(tl),PR(tl),PR(temp2));
      }
      else
      {
        int shift=((constmap[i][s]+offset)&3)<<3;
        uint32_t mask=~UINT32_C(0);
        if (opcode[i]==0x26) { //LWR
          shift^=24;
          mask>>=shift;
        } else { //LWL
          mask<<=shift;
        }

        if((constmap[i][s]+offset)&3)
          emit_andimm(addr,~3,temp2);

        if(shift) {
          emit_readword_indexed_tlb(0,temp2,map,temp2);
          if (opcode[i]==0x26) emit_shrimm(temp2,shift,temp2);
          else emit_shlimm(temp2,shift,temp2);
          emit_andimm(tl,~mask,tl);
          emit_or(temp2,tl,tl);
        }
        else
          emit_readword_indexed_tlb(0,temp2,map,tl);
      }
    }
    if(opcode[i]==0x1A||opcode[i]==0x1B) { // LDL/LDR
      assert(tl>=0);
      assert(th>=0);
      assert(temp2h>=0);
      if(!c) {
        u_int *b1,*b2;
        p_rlwinm(PR(temp),PR(addr),3,26,28);        // (addr&7)*8
        p_rlwinm(PR(temp2),PR(addr),0,0,28);        // addr&~7
        emit_readdword_indexed_tlb(0,temp2,map,temp2h,temp2);
        p_rlwinm_(R0,PR(temp),0,26,26);             // cr0.eq = !(addr&4)
        p_rlwinm(PR(temp),PR(temp),0,27,28);        // (addr&3)*8
        if (opcode[i]==0x1A) { // LDL
          b1=p_bc_fwd(BO_FALSE,CR0_EQ);             // addr&4 -> high part
          p_slw(PR(temp2h),PR(temp2h),PR(temp));
          p_subfic(R0,PR(temp),32);
          p_srw(R0,PR(temp2),R0);
          p_or(PR(th),PR(temp2h),R0);
          p_slw(PR(temp2),PR(temp2),PR(temp));
          p_li(R0,-1);
          p_slw(R0,R0,PR(temp));
          p_andc(PR(tl),PR(tl),R0);
          p_or(PR(tl),PR(tl),PR(temp2));
          b2=(u_int *)out; output_w32(0x48000000u);
          p_bc_here(b1);
          p_slw(PR(temp2),PR(temp2),PR(temp));
          p_li(R0,-1);
          p_slw(R0,R0,PR(temp));
          p_andc(PR(th),PR(th),R0);
          p_or(PR(th),PR(th),PR(temp2));
          *b2|=(u_int)((u_char *)out-(u_char *)b2)&0x03fffffc;
        }
        if (opcode[i]==0x1B) { // LDR
          p_xori(PR(temp),PR(temp),24);
          b1=p_bc_fwd(BO_TRUE,CR0_EQ);              // !(addr&4) -> low part
          p_srw(PR(temp2),PR(temp2),PR(temp));
          p_subfic(R0,PR(temp),32);
          p_slw(R0,PR(temp2h),R0);
          p_or(PR(tl),PR(temp2),R0);
          p_srw(PR(temp2h),PR(temp2h),PR(temp));
          p_li(R0,-1);
          p_srw(R0,R0,PR(temp));
          p_andc(PR(th),PR(th),R0);
          p_or(PR(th),PR(th),PR(temp2h));
          b2=(u_int *)out; output_w32(0x48000000u);
          p_bc_here(b1);
          p_srw(PR(temp2h),PR(temp2h),PR(temp));
          p_li(R0,-1);
          p_srw(R0,R0,PR(temp));
          p_andc(PR(tl),PR(tl),R0);
          p_or(PR(tl),PR(tl),PR(temp2h));
          *b2|=(u_int)((u_char *)out-(u_char *)b2)&0x03fffffc;
        }
      }
      else
      {
        int shift=((constmap[i][s]+offset)&7)<<3;
        uint64_t mask=~UINT64_C(0);
        if (opcode[i]==0x1B) { //LDR
          shift^=56;
          mask>>=shift;
        } else { //LDL
          mask<<=shift;
        }

        if((constmap[i][s]+offset)&7)
          emit_andimm(addr,~7,temp2);

        if(shift) {
          emit_readdword_indexed_tlb(0,temp2,map,temp2h,temp2);
          if (opcode[i]==0x1B) {
            if(shift<32) {
              emit_shrdimm(temp2,temp2h,shift,temp2);
              emit_shrimm(temp2h,shift,temp2h);
            }else{
              if(shift>32) emit_shrimm(temp2h,shift-32,temp2);
              else emit_mov(temp2h,temp2);
              emit_zeroreg(temp2h);
            }
          } else {
            if(shift<32) {
              emit_shldimm(temp2h,temp2,shift,temp2h);
              emit_shlimm(temp2,shift,temp2);
            }else{
              if(shift>32) emit_shlimm(temp2,shift-32,temp2h);
              else emit_mov(temp2,temp2h);
              emit_zeroreg(temp2);
            }
          }
          emit_andimm(tl,~mask,tl);
          emit_andimm(th,~mask>>32,th);
          emit_or(temp2,tl,tl);
          emit_or(temp2h,th,th);
        }
        else
          emit_readdword_indexed_tlb(0,temp2,map,th,tl);
      }
    }
  }
  if(jaddr) {
    add_stub(type,jaddr,(intptr_t)out,i,addr,(intptr_t)i_regs,ccadj[i],reglist);
  } else if(c&&!memtarget) {
    inline_readstub(type,i,(constmap[i][s]+offset),addr,i_regs,rt1[i],ccadj[i],reglist);
  }
#else
  inline_readstub(type,i,c?(constmap[i][s]+offset):0,addr,i_regs,rt1[i],ccadj[i],reglist);
#endif
}
#define loadlr_assemble loadlr_assemble_ppc

/* COP1 is emulated with the C helpers of fpu.h */

static void cop1_usable_check(int i,struct regstat *i_regs)
{
  if(!cop1_usable) {
    signed char rs=get_reg(i_regs->regmap,CSREG);
    assert(rs>=0);
    emit_testimm(rs,CP0_STATUS_CU1);
    intptr_t jaddr=(intptr_t)out;
    emit_jeq(0);
    add_stub(FP_STUB,jaddr,(intptr_t)out,i,rs,(intptr_t)i_regs,is_delayslot,0);
    cop1_usable=1;
  }
}

static u_int fpu_reglist(struct regstat *i_regs)
{
  u_int hr,reglist=0;
  for(hr=0;hr<HOST_REGS;hr++) {
    if(i_regs->regmap[hr]>=0) reglist|=1<<hr;
  }
  return reglist;
}

static void emit_fpr_ptr(int dbl,int r,int hr)
{
  if(dbl) emit_readptr((intptr_t)&g_dev.r4300.new_dynarec_hot_state.cp1_regs_double[r],hr);
  else emit_readptr((intptr_t)&g_dev.r4300.new_dynarec_hot_state.cp1_regs_simple[r],hr);
}

static void fconv_assemble_ppc(int i,struct regstat *i_regs)
{
  signed char temp=get_reg(i_regs->regmap,-1);
  assert(temp>=0);
  cop1_usable_check(i,i_regs);

  int fmt=opcode2[i];            // 0x10 S, 0x11 D, 0x14 W, 0x15 L
  int fn=source[i]&0x3f;
  int fs=(source[i]>>11)&0x1f;
  int fd=(source[i]>>6)&0x1f;
  int src_dbl=(fmt==0x11||fmt==0x15);
  int dst_dbl;
  intptr_t func=0;
  int with_fcr31=1;

  if(fn==0x20) { dst_dbl=0; // CVT.S
    if(fmt==0x14) func=(intptr_t)cvt_s_w;
    if(fmt==0x15) func=(intptr_t)cvt_s_l;
    if(fmt==0x11) func=(intptr_t)cvt_s_d;
  } else if(fn==0x21) { dst_dbl=1; // CVT.D
    if(fmt==0x14) func=(intptr_t)cvt_d_w;
    if(fmt==0x15) func=(intptr_t)cvt_d_l;
    if(fmt==0x10) func=(intptr_t)cvt_d_s;
  } else if(fn==0x24) { dst_dbl=0; // CVT.W
    if(fmt==0x10) func=(intptr_t)cvt_w_s;
    if(fmt==0x11) func=(intptr_t)cvt_w_d;
  } else if(fn==0x25) { dst_dbl=1; // CVT.L
    if(fmt==0x10) func=(intptr_t)cvt_l_s;
    if(fmt==0x11) func=(intptr_t)cvt_l_d;
  } else if(fn>=0x08&&fn<=0x0f) {
    static void * const tab[2][8] = {
      { (void*)round_l_s,(void*)trunc_l_s,(void*)ceil_l_s,(void*)floor_l_s,
        (void*)round_w_s,(void*)trunc_w_s,(void*)ceil_w_s,(void*)floor_w_s },
      { (void*)round_l_d,(void*)trunc_l_d,(void*)ceil_l_d,(void*)floor_l_d,
        (void*)round_w_d,(void*)trunc_w_d,(void*)ceil_w_d,(void*)floor_w_d } };
    with_fcr31=0;
    dst_dbl=(fn<0x0c);
    if(fmt==0x10||fmt==0x11) func=(intptr_t)tab[fmt&1][fn-8];
  } else dst_dbl=0;

  if(!func) {
    DebugMessage(M64MSG_ERROR, "fconv: unhandled fmt %x fn %x", fmt, fn);
    return;
  }
  u_int reglist=fpu_reglist(i_regs);
  signed char fsr=get_reg(i_regs->regmap,FSREG);
  if(fsr>=0) { emit_storereg(FSREG,fsr); reglist&=~(1<<fsr); }
  save_regs(reglist);
  if(with_fcr31) {
    emit_addimm(FP,fp_fcr31,ARG1_REG);
    emit_fpr_ptr(src_dbl,fs,ARG2_REG);
    emit_fpr_ptr(dst_dbl,fd,ARG3_REG);
  }else{
    emit_fpr_ptr(src_dbl,fs,ARG1_REG);
    emit_fpr_ptr(dst_dbl,fd,ARG2_REG);
  }
  emit_call(func);
  restore_regs(reglist);
  if(fsr>=0) emit_loadreg(FSREG,fsr);
}
#define fconv_assemble fconv_assemble_ppc

static void fcomp_assemble(int i,struct regstat *i_regs)
{
  signed char fs=get_reg(i_regs->regmap,FSREG);
  signed char temp=get_reg(i_regs->regmap,-1);
  assert(temp>=0);
  cop1_usable_check(i,i_regs);

#ifndef INTERPRET_FCOMP
  if((source[i]&0x3f)==0x30) {
    emit_andimm(fs,~0x800000,fs);
    return;
  }

  if((source[i]&0x3e)==0x38) {
    // sf/ngle - these should throw exceptions for NaNs
    emit_andimm(fs,~0x800000,fs);
    return;
  }
#endif

  static void * const tab[2][16] = {
    { (void*)c_f_s,(void*)c_un_s,(void*)c_eq_s,(void*)c_ueq_s,(void*)c_olt_s,(void*)c_ult_s,(void*)c_ole_s,(void*)c_ule_s,
      (void*)c_sf_s,(void*)c_ngle_s,(void*)c_seq_s,(void*)c_ngl_s,(void*)c_lt_s,(void*)c_nge_s,(void*)c_le_s,(void*)c_ngt_s },
    { (void*)c_f_d,(void*)c_un_d,(void*)c_eq_d,(void*)c_ueq_d,(void*)c_olt_d,(void*)c_ult_d,(void*)c_ole_d,(void*)c_ule_d,
      (void*)c_sf_d,(void*)c_ngle_d,(void*)c_seq_d,(void*)c_ngl_d,(void*)c_lt_d,(void*)c_nge_d,(void*)c_le_d,(void*)c_ngt_d } };
  int dbl=(opcode2[i]==0x11);
  int fn=source[i]&0xf;
  u_int reglist=fpu_reglist(i_regs);
  reglist&=~(1<<fs);
  emit_storereg(FSREG, fs);
  save_regs(reglist);
  emit_addimm(FP,fp_fcr31,ARG1_REG);
  if(dbl&&fn==0) {
    emit_call((intptr_t)tab[1][0]);  /* c_f_d(fcr31) */
  }else{
    emit_fpr_ptr(dbl,(source[i]>>11)&0x1f,ARG2_REG);
    emit_fpr_ptr(dbl,(source[i]>>16)&0x1f,ARG3_REG);
    emit_call((intptr_t)tab[dbl][fn]);
  }
  restore_regs(reglist);
  emit_loadreg(FSREG,fs);
}

static void float_assemble(int i,struct regstat *i_regs)
{
  signed char temp=get_reg(i_regs->regmap,-1);
  assert(temp>=0);
  cop1_usable_check(i,i_regs);

  int dbl=(opcode2[i]==0x11);
  int fn=source[i]&0x3f;
  int fs=(source[i]>>11)&0x1f;
  int ft=(source[i]>>16)&0x1f;
  int fd=(source[i]>>6)&0x1f;
  static void * const tab[2][8] = {
    { (void*)add_s,(void*)sub_s,(void*)mul_s,(void*)div_s,(void*)sqrt_s,(void*)abs_s,(void*)mov_s,(void*)neg_s },
    { (void*)add_d,(void*)sub_d,(void*)mul_d,(void*)div_d,(void*)sqrt_d,(void*)abs_d,(void*)mov_d,(void*)neg_d } };
  if(fn>7) {
    DebugMessage(M64MSG_ERROR, "float: unhandled fn %x", fn);
    return;
  }
  u_int reglist=fpu_reglist(i_regs);
  signed char fsr=get_reg(i_regs->regmap,FSREG);
  if(fsr>=0) { emit_storereg(FSREG,fsr); reglist&=~(1<<fsr); }
  save_regs(reglist);
  if(fn<=3) { // add/sub/mul/div
    emit_addimm(FP,fp_fcr31,ARG1_REG);
    emit_fpr_ptr(dbl,fs,ARG2_REG);
    emit_fpr_ptr(dbl,ft,ARG3_REG);
    emit_fpr_ptr(dbl,fd,ARG4_REG);
  } else if(fn==6) { // mov(src,dst)
    emit_fpr_ptr(dbl,fs,ARG1_REG);
    emit_fpr_ptr(dbl,fd,ARG2_REG);
  } else { // sqrt/abs/neg(fcr31,src,dst)
    emit_addimm(FP,fp_fcr31,ARG1_REG);
    emit_fpr_ptr(dbl,fs,ARG2_REG);
    emit_fpr_ptr(dbl,fd,ARG3_REG);
  }
  emit_call((intptr_t)tab[dbl][fn]);
  restore_regs(reglist);
  if(fsr>=0) emit_loadreg(FSREG,fsr);
}

static void multdiv_assemble_ppc(int i,struct regstat *i_regs)
{
  //  case 0x18: MULT
  //  case 0x19: MULTU
  //  case 0x1A: DIV
  //  case 0x1B: DIVU
  //  case 0x1C: DMULT
  //  case 0x1D: DMULTU
  //  case 0x1E: DDIV
  //  case 0x1F: DDIVU
  if(rs1[i]&&rs2[i])
  {
    if((opcode2[i]&4)==0) // 32-bit
    {
      signed char r1=get_reg(i_regs->regmap,rs1[i]);
      signed char r2=get_reg(i_regs->regmap,rs2[i]);
      signed char hi=get_reg(i_regs->regmap,HIREG);
      signed char lo=get_reg(i_regs->regmap,LOREG);
      assert(r1>=0);
      assert(r2>=0);
      assert(hi>=0);
      assert(lo>=0);
      u_int a=PR(r1), b=PR(r2), h=PR(hi), l=PR(lo), t=PR(HOST_TEMPREG);
      if(opcode2[i]==0x18||opcode2[i]==0x19) // MULT/MULTU
      {
        p_mullw(R0,a,b);
        if(opcode2[i]==0x18) p_mulhw(h,a,b);
        else p_mulhwu(h,a,b);
        p_mr(l,R0);
      }
      else if(opcode2[i]==0x1A) // DIV
      {
        u_int *bnz,*bdiv,*bend1,*bend2;
        p_cmpwi(0,b,0);
        bnz=p_bc_fwd(BO_FALSE,CR0_EQ);
        // division by zero: lo = (a<0)?1:-1, hi = a
        p_srawi(R0,a,31);
        p_add(R0,R0,R0);
        p_mr(h,a);
        p_nor(l,R0,R0);
        bend1=(u_int *)out; output_w32(0x48000000u);
        p_bc_here(bnz);
        // INT_MIN / -1: lo = a, hi = 0
        p_cmpwi(7,b,-1);
        bdiv=p_bc_fwd(BO_FALSE,CR7_EQ);
        p_lis(R0,(int)0x8000);
        p_cmpw(7,a,R0);
        u_int *bdiv2=p_bc_fwd(BO_FALSE,CR7_EQ);
        p_mr(l,a);
        p_li(h,0);
        bend2=(u_int *)out; output_w32(0x48000000u);
        p_bc_here(bdiv);
        p_bc_here(bdiv2);
        p_divw(R0,a,b);
        p_mullw(t,R0,b);
        p_subf(t,t,a);
        p_mr(l,R0);
        p_mr(h,t);
        *bend1|=(u_int)((u_char *)out-(u_char *)bend1)&0x03fffffc;
        *bend2|=(u_int)((u_char *)out-(u_char *)bend2)&0x03fffffc;
      }
      else if(opcode2[i]==0x1B) // DIVU
      {
        u_int *bnz,*bend;
        p_cmpwi(0,b,0);
        bnz=p_bc_fwd(BO_FALSE,CR0_EQ);
        // division by zero: lo = -1, hi = a
        p_mr(h,a);
        p_li(l,-1);
        bend=(u_int *)out; output_w32(0x48000000u);
        p_bc_here(bnz);
        p_divwu(R0,a,b);
        p_mullw(t,R0,b);
        p_subf(t,t,a);
        p_mr(l,R0);
        p_mr(h,t);
        *bend|=(u_int)((u_char *)out-(u_char *)bend)&0x03fffffc;
      }
    }
    else // 64-bit
    {
      u_int reglist=0;
      signed char r1h=get_reg(i_regs->regmap,rs1[i]|64);
      signed char r1l=get_reg(i_regs->regmap,rs1[i]);
      signed char r2h=get_reg(i_regs->regmap,rs2[i]|64);
      signed char r2l=get_reg(i_regs->regmap,rs2[i]);
      signed char hih=get_reg(i_regs->regmap,HIREG|64);
      signed char hil=get_reg(i_regs->regmap,HIREG);
      signed char loh=get_reg(i_regs->regmap,LOREG|64);
      signed char lol=get_reg(i_regs->regmap,LOREG);
      assert(r1h>=0);
      assert(r2h>=0);
      assert(r1l>=0);
      assert(r2l>=0);

      for(int hr=0;hr<HOST_REGS;hr++) {
        if(i_regs->regmap[hr]>=0) reglist|=1<<hr;
      }

      //Don't save lo and hi regs are they will be overwritten anyway
      if(hih>=0) reglist&=~(1<<hih);
      if(hil>=0) reglist&=~(1<<hil);
      if(loh>=0) reglist&=~(1<<loh);
      if(lol>=0) reglist&=~(1<<lol);

      emit_writeword(r1l,((intptr_t)&g_dev.r4300.new_dynarec_hot_state.rs)+ND_LO_OFS);
      emit_writeword(r1h,((intptr_t)&g_dev.r4300.new_dynarec_hot_state.rs)+ND_HI_OFS);
      emit_writeword(r2l,((intptr_t)&g_dev.r4300.new_dynarec_hot_state.rt)+ND_LO_OFS);
      emit_writeword(r2h,((intptr_t)&g_dev.r4300.new_dynarec_hot_state.rt)+ND_HI_OFS);

      save_regs(reglist);

      if(opcode2[i]==0x1C) // DMULT
        emit_call((intptr_t)cached_interp_DMULT);
      else if(opcode2[i]==0x1D) // DMULTU
        emit_call((intptr_t)cached_interp_DMULTU);
      else if(opcode2[i]==0x1E) // DDIV
        emit_call((intptr_t)cached_interp_DDIV);
      else if(opcode2[i]==0x1F) // DDIVU
        emit_call((intptr_t)cached_interp_DDIVU);

      restore_regs(reglist);
      if(hih>=0) emit_loadreg(HIREG|64,hih);
      if(hil>=0) emit_loadreg(HIREG,hil);
      if(loh>=0) emit_loadreg(LOREG|64,loh);
      if(lol>=0) emit_loadreg(LOREG,lol);
    }
  }
  else
  {
    // Multiply by zero is zero.
    // MIPS does not have a divide by zero exception.
    // The result is undefined, we return zero.
    signed char hr=get_reg(i_regs->regmap,HIREG);
    signed char lr=get_reg(i_regs->regmap,LOREG);
    if(hr>=0) emit_zeroreg(hr);
    if(lr>=0) emit_zeroreg(lr);
  }
}
#define multdiv_assemble multdiv_assemble_ppc

/* Mini hash table for return addresses: entries are {vaddr, host addr} */
static void do_preload_rhash(int r) {
  (void)r;
}

static void do_preload_rhtbl(int ht) {
  emit_addimm(FP,fp_mini_ht(0,0),ht);
}

static void do_rhash(int rs,int rh) {
  emit_andimm(rs,0xf8,rh);
}

static void do_miniht_load(int ht,int rh) {
  assem_debug("add %s,%s,%s; lwz %s,0(%s)",regname[ht],regname[ht],regname[rh],regname[rh],regname[ht]);
  p_add(PR(ht),PR(ht),PR(rh));
  p_lwz(PR(rh),0,PR(ht));
}

static void do_miniht_jump(int rs,int rh,int ht) {
  p_cmpw(0,PR(rh),PR(rs));
  p_bc(BO_FALSE,CR0_EQ,16);
  p_lwz(R0,4,PR(ht));
  p_mtctr(R0);
  output_w32(PPC_BCTR);
  emit_jmp(jump_vaddr_reg[rs]);
}

static void do_miniht_insert(u_int return_address,int rt,int temp) {
  emit_movimm(return_address,rt); // PC into link register
  add_to_linker((intptr_t)out,return_address,1);
  p_movimm_fixed(PR(temp),0);     // host address, patched by set_jump_target
  emit_writeword(temp,(intptr_t)&g_dev.r4300.new_dynarec_hot_state.mini_ht[(return_address&0xFF)>>3][1]);
  emit_writeword(rt,(intptr_t)&g_dev.r4300.new_dynarec_hot_state.mini_ht[(return_address&0xFF)>>3][0]);
}

// Mark the areas that need to be cleared, and then only clear these areas once.
static void do_clear_cache(void)
{
  int i,j;
  for (i=0;i<(1<<(TARGET_SIZE_2-17));i++)
  {
    u_int bitmap=needs_clear_cache[i];
    if(bitmap) {
      uintptr_t start,end;
      for(j=0;j<32;j++)
      {
        if(bitmap&(1<<j)) {
          start=(uintptr_t)base_addr+i*131072+j*4096;
          end=start+4095;
          j++;
          while(j<32) {
            if(bitmap&(1<<j)) {
              end+=4096;
              j++;
            }else{
              cache_flush((void *)start,(void *)end);
              break;
            }
          }
          if(j==32) cache_flush((void *)start,(void *)end);
        }
      }
      needs_clear_cache[i]=0;
    }
  }
}

static void invalidate_addr(u_int addr)
{
  invalidate_block(addr>>12);
}

/* ------------------------------------------------------------------------ */
/* Linkage (generated at the end of the code cache)                         */
/* ------------------------------------------------------------------------ */

u_int verify_dirty(struct ll_entry * head);
void *get_addr(u_int vaddr);
void *dynamic_linker(void * src, u_int vaddr);
void *dynamic_linker_ds(void * src, u_int vaddr);
void* SYSCALL_new(void);
void* ERET_new(void);
void* cop1_unusable(void);
void dynarec_gen_interrupt(void);

#define P_FP   31
#define P_CC   14   /* PR(HOST_CCREG) */

static void lk_jump_r3(void)
{
  p_mtctr(3);
  output_w32(PPC_BCTR);
}
static void lk_branch_stop_if_ne(void)
{
  intptr_t disp=(intptr_t)ppc_linkage[LK_STOP]-(intptr_t)out;
  p_bc(BO_FALSE,CR0_EQ,(int)disp);
}

static void generate_linkage(void)
{
  u_char *save_out=out;
  u_char *area=(u_char *)base_addr+(1<<TARGET_SIZE_2)-JUMP_TABLE_SIZE;
  int hr;
  out=area;

  assert(PR(HOST_CCREG)==P_CC);
  assert(PR(FP)==P_FP);

  /* void enter(struct new_dynarec_hot_state *fp, void *entry) */
  ppc_linkage[LK_ENTER]=(uintptr_t)out;
  p_stwu(1,-FRAME_SIZE,1);
  p_mflr(R0);
  p_stw(R0,FRAME_SIZE+4,1);
  p_stmw(14,FRAME_GPR_SAVE,1);
  p_mr(P_FP,3);
  p_mtctr(4);
  p_lwz(P_CC,fp_cycle_count,P_FP);
  output_w32(PPC_BCTR);

  /* new_dyna_stop: return from enter() */
  ppc_linkage[LK_STOP]=(uintptr_t)out;
  p_lmw(14,FRAME_GPR_SAVE,1);
  p_lwz(R0,FRAME_SIZE+4,1);
  p_mtlr(R0);
  p_addi(1,1,FRAME_SIZE);
  output_w32(PPC_BLR);

  /* jump_vaddr: r3 = vaddr */
  ppc_linkage[LK_JUMP_VADDR]=(uintptr_t)out;
  p_call((uintptr_t)get_addr_ht);
  lk_jump_r3();

  for(hr=0;hr<32;hr++) jump_vaddr_reg[hr]=(u_int)ppc_linkage[LK_BREAKPOINT];
  for(hr=0;hr<HOST_REGS;hr++) {
    if(hr==EXCLUDE_REG) continue;
    if(PR(hr)==3) { jump_vaddr_reg[hr]=(u_int)ppc_linkage[LK_JUMP_VADDR]; continue; }
    jump_vaddr_reg[hr]=(u_int)(uintptr_t)out;
    p_mr(3,PR(hr));
    output_w32(genb((intptr_t)out,(intptr_t)ppc_linkage[LK_JUMP_VADDR]));
  }

  /* verify_code: r3 = head; returns if clean, else jumps to the block */
  ppc_linkage[LK_VERIFY_CODE]=(uintptr_t)out;
  p_mflr(R0);
  p_stw(R0,FRAME_LR_VERIFY,1);
  p_call((uintptr_t)verify_dirty);
  p_lwz(R0,FRAME_LR_VERIFY,1);
  p_mtlr(R0);
  p_cmpwi(0,3,0);
  output_w32(0x4d820020u);   /* beqlr */
  p_call((uintptr_t)get_addr);
  lk_jump_r3();

  /* cc_interrupt (called) */
  ppc_linkage[LK_CC_INTERRUPT]=(uintptr_t)out;
  p_stw(P_CC,fp_cycle_count,P_FP);
  p_li(R0,0);
  p_stw(R0,fp_pending_exception,P_FP);
  p_mflr(R0);
  p_stw(R0,FRAME_LR_CC,1);
  p_call((uintptr_t)dynarec_gen_interrupt);
  p_lwz(R0,FRAME_LR_CC,1);
  p_mtlr(R0);
  p_lwz(P_CC,fp_cycle_count,P_FP);
  p_lwz(4,fp_pending_exception,P_FP);
  p_lwz(5,fp_stop,P_FP);
  p_cmpwi(0,5,0);
  lk_branch_stop_if_ne();
  p_cmpwi(0,4,0);
  output_w32(0x4d820020u);   /* beqlr */
  p_lwz(3,fp_pcaddr,P_FP);
  p_call((uintptr_t)get_addr_ht);
  lk_jump_r3();

  /* do_interrupt (jumped to) */
  ppc_linkage[LK_DO_INTERRUPT]=(uintptr_t)out;
  p_lwz(5,fp_stop,P_FP);
  p_cmpwi(0,5,0);
  lk_branch_stop_if_ne();
  p_lwz(3,fp_pcaddr,P_FP);
  p_call((uintptr_t)get_addr_ht);
  p_lwz(P_CC,fp_cycle_count,P_FP);
  lk_jump_r3();

  /* fp_exception: r3 = pc */
  ppc_linkage[LK_FP_EXCEPTION]=(uintptr_t)out;
  p_stw(3,fp_pcaddr,P_FP);
  p_call((uintptr_t)cop1_unusable);
  lk_jump_r3();

  /* jump_syscall: r3 = pc */
  ppc_linkage[LK_JUMP_SYSCALL]=(uintptr_t)out;
  p_stw(3,fp_pcaddr,P_FP);
  p_call((uintptr_t)SYSCALL_new);
  lk_jump_r3();

  /* jump_eret */
  ppc_linkage[LK_JUMP_ERET]=(uintptr_t)out;
  p_stw(P_CC,fp_cycle_count,P_FP);
  p_call((uintptr_t)ERET_new);
  p_lwz(P_CC,fp_cycle_count,P_FP);
  p_cmpwi(0,3,0);
  {
    intptr_t disp=(intptr_t)ppc_linkage[LK_STOP]-(intptr_t)out;
    p_bc(BO_TRUE,CR0_EQ,(int)disp);
  }
  lk_jump_r3();

  /* dyna_linker: r3 = branch address, r4 = target vaddr */
  ppc_linkage[LK_DYNA_LINKER]=(uintptr_t)out;
  p_call((uintptr_t)dynamic_linker);
  lk_jump_r3();

  ppc_linkage[LK_DYNA_LINKER_DS]=(uintptr_t)out;
  p_call((uintptr_t)dynamic_linker_ds);
  lk_jump_r3();

  /* breakpoint (was set above as the default jump_vaddr target) */
  {
    uintptr_t bp=(uintptr_t)out;
    output_w32(PPC_TRAP);
    output_w32(PPC_BLR);
    for(hr=0;hr<32;hr++)
      if(jump_vaddr_reg[hr]==(u_int)ppc_linkage[LK_BREAKPOINT]) jump_vaddr_reg[hr]=(u_int)bp;
    ppc_linkage[LK_BREAKPOINT]=bp;
  }

  assert(out<=(u_char *)base_addr+(1<<TARGET_SIZE_2));
  cache_flush((char *)area,(char *)out);
  out=save_out;
}

void new_dyna_start(void)
{
  void *entry=out;
  new_recompile_block(0xa4000040);
  ((void (*)(struct new_dynarec_hot_state *,void *))ppc_linkage[LK_ENTER])
    (&g_dev.r4300.new_dynarec_hot_state,entry);
}

// CPU-architecture-specific initialization
static void arch_init(void) {

  g_dev.r4300.new_dynarec_hot_state.rounding_modes[0]=0x0; // round
  g_dev.r4300.new_dynarec_hot_state.rounding_modes[1]=0x1; // trunc
  g_dev.r4300.new_dynarec_hot_state.rounding_modes[2]=0x2; // ceil
  g_dev.r4300.new_dynarec_hot_state.rounding_modes[3]=0x3; // floor

  #ifdef RAM_OFFSET
  g_dev.r4300.new_dynarec_hot_state.ram_offset=((intptr_t)g_dev.rdram.dram-(intptr_t)0x80000000)>>2;
  #endif

  generate_linkage();
}
