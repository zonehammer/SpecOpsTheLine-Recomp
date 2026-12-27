// Exercises the constructs the real generated code relies on.
#include "ppc_recomp_shared.h"

__attribute__((alias("__imp__sub_82220000"))) PPC_WEAK_FUNC(sub_82220000);
PPC_FUNC_IMPL(__imp__sub_82220000) {
	PPC_FUNC_PROLOGUE();
	uint32_t ea{};
	PPCRegister temp{};
	// mftb
	ctx.r3.u64 = PPC_QUERY_TIMEBASE();
	// mulhd
	ctx.r4.s64 = int64_t((__int128(ctx.r3.s64) * __int128(ctx.r5.s64)) >> 64);
	// stwu / lwz
	ea = -16 + ctx.r1.u32;
	PPC_STORE_U32(ea, ctx.r1.u32);
	ctx.r1.u32 = ea;
	ctx.r6.u64 = PPC_LOAD_U32(ctx.r1.u32 + 0);
	// vector op through simde
	simde_mm_store_ps(ctx.v1.f32, simde_mm_add_ps(simde_mm_load_ps(ctx.v2.f32), simde_mm_load_ps(ctx.v3.f32)));
	temp.f32 = PPCHalfToFloat(0x3C00);
	ctx.f1.f64 = double(temp.f32);
	// import call
	ctx.lr = 0x82220030;
	__imp__KeQueryPerformanceFrequency(ctx, base);
	// switch
	switch (ctx.r3.u64 & 1) {
	case 0:
		goto loc_82220038;
	case 1:
		goto loc_82220038;
	default:
		__builtin_unreachable();
	}
loc_82220038:
	ctx.r1.u32 = ctx.r1.u32 + 16;
	// bctrl (checked indirect call)
	ctx.ctr.u64 = 0x82220040;
	PPC_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

__attribute__((alias("__imp__sub_82220040"))) PPC_WEAK_FUNC(sub_82220040);
PPC_FUNC_IMPL(__imp__sub_82220040) {
	PPC_FUNC_PROLOGUE();
	ctx.r3.u64 = 0;
}

// Game functions the runtime hooks or calls: they must exist for the link.
__attribute__((alias("__imp__sub_822903D0"))) PPC_WEAK_FUNC(sub_822903D0);
PPC_FUNC_IMPL(__imp__sub_822903D0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82291740"))) PPC_WEAK_FUNC(sub_82291740);
PPC_FUNC_IMPL(__imp__sub_82291740) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82291828"))) PPC_WEAK_FUNC(sub_82291828);
PPC_FUNC_IMPL(__imp__sub_82291828) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_822919F8"))) PPC_WEAK_FUNC(sub_822919F8);
PPC_FUNC_IMPL(__imp__sub_822919F8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82291BA0"))) PPC_WEAK_FUNC(sub_82291BA0);
PPC_FUNC_IMPL(__imp__sub_82291BA0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82291DA0"))) PPC_WEAK_FUNC(sub_82291DA0);
PPC_FUNC_IMPL(__imp__sub_82291DA0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_822920F8"))) PPC_WEAK_FUNC(sub_822920F8);
PPC_FUNC_IMPL(__imp__sub_822920F8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8231CAB0"))) PPC_WEAK_FUNC(sub_8231CAB0);
PPC_FUNC_IMPL(__imp__sub_8231CAB0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8236E2B8"))) PPC_WEAK_FUNC(sub_8236E2B8);
PPC_FUNC_IMPL(__imp__sub_8236E2B8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8236E550"))) PPC_WEAK_FUNC(sub_8236E550);
PPC_FUNC_IMPL(__imp__sub_8236E550) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82374438"))) PPC_WEAK_FUNC(sub_82374438);
PPC_FUNC_IMPL(__imp__sub_82374438) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82374FA0"))) PPC_WEAK_FUNC(sub_82374FA0);
PPC_FUNC_IMPL(__imp__sub_82374FA0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82375AB8"))) PPC_WEAK_FUNC(sub_82375AB8);
PPC_FUNC_IMPL(__imp__sub_82375AB8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82375C90"))) PPC_WEAK_FUNC(sub_82375C90);
PPC_FUNC_IMPL(__imp__sub_82375C90) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82375F18"))) PPC_WEAK_FUNC(sub_82375F18);
PPC_FUNC_IMPL(__imp__sub_82375F18) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82376110"))) PPC_WEAK_FUNC(sub_82376110);
PPC_FUNC_IMPL(__imp__sub_82376110) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82376618"))) PPC_WEAK_FUNC(sub_82376618);
PPC_FUNC_IMPL(__imp__sub_82376618) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8237A0E0"))) PPC_WEAK_FUNC(sub_8237A0E0);
PPC_FUNC_IMPL(__imp__sub_8237A0E0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8237A298"))) PPC_WEAK_FUNC(sub_8237A298);
PPC_FUNC_IMPL(__imp__sub_8237A298) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8237A468"))) PPC_WEAK_FUNC(sub_8237A468);
PPC_FUNC_IMPL(__imp__sub_8237A468) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8237A9F0"))) PPC_WEAK_FUNC(sub_8237A9F0);
PPC_FUNC_IMPL(__imp__sub_8237A9F0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8237AD08"))) PPC_WEAK_FUNC(sub_8237AD08);
PPC_FUNC_IMPL(__imp__sub_8237AD08) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8252E4C8"))) PPC_WEAK_FUNC(sub_8252E4C8);
PPC_FUNC_IMPL(__imp__sub_8252E4C8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82535F78"))) PPC_WEAK_FUNC(sub_82535F78);
PPC_FUNC_IMPL(__imp__sub_82535F78) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82580AB8"))) PPC_WEAK_FUNC(sub_82580AB8);
PPC_FUNC_IMPL(__imp__sub_82580AB8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_825C9BA8"))) PPC_WEAK_FUNC(sub_825C9BA8);
PPC_FUNC_IMPL(__imp__sub_825C9BA8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_825E0A28"))) PPC_WEAK_FUNC(sub_825E0A28);
PPC_FUNC_IMPL(__imp__sub_825E0A28) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_825E4A30"))) PPC_WEAK_FUNC(sub_825E4A30);
PPC_FUNC_IMPL(__imp__sub_825E4A30) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8263DE00"))) PPC_WEAK_FUNC(sub_8263DE00);
PPC_FUNC_IMPL(__imp__sub_8263DE00) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82779D08"))) PPC_WEAK_FUNC(sub_82779D08);
PPC_FUNC_IMPL(__imp__sub_82779D08) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8289AF80"))) PPC_WEAK_FUNC(sub_8289AF80);
PPC_FUNC_IMPL(__imp__sub_8289AF80) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_828A4828"))) PPC_WEAK_FUNC(sub_828A4828);
PPC_FUNC_IMPL(__imp__sub_828A4828) {
	PPC_FUNC_PROLOGUE();
}
