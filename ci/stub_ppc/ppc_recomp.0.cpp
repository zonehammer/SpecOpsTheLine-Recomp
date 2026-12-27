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
__attribute__((alias("__imp__sub_82321EF8"))) PPC_WEAK_FUNC(sub_82321EF8);
PPC_FUNC_IMPL(__imp__sub_82321EF8) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_82322390"))) PPC_WEAK_FUNC(sub_82322390);
PPC_FUNC_IMPL(__imp__sub_82322390) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_8232B8E0"))) PPC_WEAK_FUNC(sub_8232B8E0);
PPC_FUNC_IMPL(__imp__sub_8232B8E0) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_8232D6B0"))) PPC_WEAK_FUNC(sub_8232D6B0);
PPC_FUNC_IMPL(__imp__sub_8232D6B0) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_823A9530"))) PPC_WEAK_FUNC(sub_823A9530);
PPC_FUNC_IMPL(__imp__sub_823A9530) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_823A9BF8"))) PPC_WEAK_FUNC(sub_823A9BF8);
PPC_FUNC_IMPL(__imp__sub_823A9BF8) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_823AA248"))) PPC_WEAK_FUNC(sub_823AA248);
PPC_FUNC_IMPL(__imp__sub_823AA248) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_824D4640"))) PPC_WEAK_FUNC(sub_824D4640);
PPC_FUNC_IMPL(__imp__sub_824D4640) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_826496A8"))) PPC_WEAK_FUNC(sub_826496A8);
PPC_FUNC_IMPL(__imp__sub_826496A8) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_8264C2C8"))) PPC_WEAK_FUNC(sub_8264C2C8);
PPC_FUNC_IMPL(__imp__sub_8264C2C8) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_8286C700"))) PPC_WEAK_FUNC(sub_8286C700);
PPC_FUNC_IMPL(__imp__sub_8286C700) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_82BD90C8"))) PPC_WEAK_FUNC(sub_82BD90C8);
PPC_FUNC_IMPL(__imp__sub_82BD90C8) {
	PPC_FUNC_PROLOGUE();
}

__attribute__((alias("__imp__sub_82C6F3C0"))) PPC_WEAK_FUNC(sub_82C6F3C0);
PPC_FUNC_IMPL(__imp__sub_82C6F3C0) {
	PPC_FUNC_PROLOGUE();
}
