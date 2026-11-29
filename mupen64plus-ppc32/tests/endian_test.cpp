// Endian self test for the GLideN64 / mupen64plus big-endian port.
//
// N64 memory is built exactly like mupen64plus-core keeps it: an array of
// host-native 32-bit words whose numeric value is the big-endian N64 word.
// Every check compares against absolute N64 values, so the same program must
// report 0 failures on a little-endian host (x86) and on a big-endian host
// (32-bit PowerPC, run through qemu-ppc).
//
// Build (from the repo root):
//   g++ -std=c++17 -I GLideN64/src -I mupen64plus-core/src/api tests/endian_test.cpp GLideN64/src/convert.cpp
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>

#include "Types.h"
#include "GBI.h"
#include "gDP.h"
#include "convert.h"
#include "uCodes/ZSort.h"
#include "m64p_plugin.h"

static int g_fail = 0, g_ok = 0;
#define CHECK(cond) do { if (cond) ++g_ok; else { ++g_fail; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

// N64 byte stream -> core RDRAM representation (native words, BE numeric value)
static std::vector<u32> makeRdram(const std::vector<u8> & n64)
{
	std::vector<u32> words((n64.size() + 3) / 4, 0);
	for (size_t i = 0; i < n64.size(); ++i)
		words[i / 4] |= u32(n64[i]) << (24 - 8 * (i % 4));
	return words;
}

static void put16(std::vector<u8> & b, size_t off, u16 v) { b[off] = u8(v >> 8); b[off + 1] = u8(v); }

int main()
{
	const bool be = []{ const u32 one = 1; return *reinterpret_cast<const u8*>(&one) == 0; }();
	std::printf("host: %s-endian, GLIDEN64_BIG_ENDIAN %s\n", be ? "big" : "little",
#ifdef GLIDEN64_BIG_ENDIAN
		"defined"
#else
		"not defined"
#endif
	);
	CHECK(be == (BYTE_XOR == 0));

	// ---- raw sub-word access
	std::vector<u8> n64(64);
	for (size_t i = 0; i < n64.size(); ++i) n64[i] = u8(0x10 + i);
	std::vector<u32> rd = makeRdram(n64);
	const u8 * RDRAM = reinterpret_cast<const u8*>(rd.data());
	for (u32 a = 0; a < 16; ++a)
		CHECK(RDRAM[a ^ BYTE_XOR] == n64[a]);
	for (u32 a = 0; a < 16; a += 2)
		CHECK(*reinterpret_cast<const u16*>(RDRAM + (a ^ HALF_XOR)) == u16((n64[a] << 8) | n64[a + 1]));
	for (u32 i = 0; i < 8; ++i)
		CHECK(reinterpret_cast<const u16*>(RDRAM)[i ^ HALFIDX_XOR] == u16((n64[2*i] << 8) | n64[2*i + 1]));
	CHECK(rd[0] == 0x10111213u);

	// ---- Vertex (libultra Vtx: s16 x,y,z; u16 flag; s16 s,t; u8 r,g,b,a)
	{
		std::vector<u8> v(16);
		put16(v, 0, u16(-100)); put16(v, 2, 200); put16(v, 4, u16(-300)); put16(v, 6, 0xBEEF);
		put16(v, 8, 0x1234); put16(v, 10, u16(-2)); v[12] = 0xA1; v[13] = 0xB2; v[14] = 0xC3; v[15] = 0xD4;
		std::vector<u32> w = makeRdram(v);
		const Vertex * p = reinterpret_cast<const Vertex*>(w.data());
		CHECK(p->x == -100); CHECK(p->y == 200); CHECK(p->z == -300); CHECK(p->flag == 0xBEEF);
		CHECK(p->s == 0x1234); CHECK(p->t == -2);
		CHECK(p->color.r == 0xA1); CHECK(p->color.g == 0xB2); CHECK(p->color.b == 0xC3); CHECK(p->color.a == 0xD4);
		CHECK(p->normal.x == s8(0xA1)); CHECK(p->normal.y == s8(0xB2)); CHECK(p->normal.z == s8(0xC3));
		const SWVertex * sw = reinterpret_cast<const SWVertex*>(w.data());
		CHECK(sw->x == -100); CHECK(sw->y == 200); CHECK(sw->z == -300); CHECK(sw->flag == 0xBEEF);
		const PDVertex * pd = reinterpret_cast<const PDVertex*>(w.data());
		CHECK(pd->x == -100); CHECK(pd->ci == 0xBEEF); CHECK(pd->s == 0x1234); CHECK(pd->t == -2);
	}
	// ---- Light (u8 r,g,b,pad; r2,g2,b2,pad; s8 x,y,z,pad)
	{
		std::vector<u8> l = { 0x11,0x22,0x33,0x00, 0x44,0x55,0x66,0x00, 0x81,0x7F,0x05,0x00 };
		std::vector<u32> w = makeRdram(l);
		const Light * p = reinterpret_cast<const Light*>(w.data());
		CHECK(p->r == 0x11); CHECK(p->g == 0x22); CHECK(p->b == 0x33);
		CHECK(p->r2 == 0x44); CHECK(p->g2 == 0x55); CHECK(p->b2 == 0x66);
		CHECK(p->x == -127); CHECK(p->y == 127); CHECK(p->z == 5);
	}
	// ---- DKRTriangle (u8 flag,v0,v1,v2; s16 s0,t0; ...)
	{
		std::vector<u8> t(16, 0);
		t[0] = 0x40; t[1] = 1; t[2] = 2; t[3] = 3; put16(t, 4, 0x0102); put16(t, 6, 0x0304);
		std::vector<u32> w = makeRdram(t);
		const DKRTriangle * p = reinterpret_cast<const DKRTriangle*>(w.data());
		CHECK(p->flag == 0x40); CHECK(p->v0 == 1); CHECK(p->v1 == 2); CHECK(p->v2 == 3);
		CHECK(p->s0 == 0x0102); CHECK(p->t0 == 0x0304);
	}
	// ---- zSortVDest in DMEM (s16 sx,sy; s32 invw; s16 xi,yi; u8 cc,fog; s16 wi)
	{
		std::vector<u8> d(16, 0);
		put16(d, 0, 10); put16(d, 2, 20); d[4] = 0x12; d[5] = 0x34; d[6] = 0x56; d[7] = 0x78;
		put16(d, 8, 30); put16(d, 10, 40); d[12] = 0xCC; d[13] = 0xF0; put16(d, 14, 0x7777);
		std::vector<u32> w = makeRdram(d);
		const zSortVDest * p = reinterpret_cast<const zSortVDest*>(w.data());
		CHECK(p->sx == 10); CHECK(p->sy == 20); CHECK(p->invw == 0x12345678);
		CHECK(p->xi == 30); CHECK(p->yi == 40); CHECK(p->cc == 0xCC); CHECK(p->fog == 0xF0); CHECK(p->wi == 0x7777);
	}

	// ---- UnswapCopyWrap: TMEM must receive N64 byte order, also for unaligned starts
	for (u32 start = 0; start < 4; ++start) {
		u8 dst[32] = {};
		UnswapCopyWrap(RDRAM, start, dst, 0, 31, 21);
		bool ok = true;
		for (u32 i = 0; i < 21; ++i) ok = ok && dst[i] == n64[start + i];
		CHECK(ok);
	}
	// ---- CopyRdramToLEImage: byte image of a little-endian host
	for (u32 start = 0; start < 4; ++start) {
		u8 dst[24] = {};
		CopyRdramToLEImage(dst, RDRAM + start, 17);
		bool ok = true;
		for (u32 i = 0; i < 17; ++i) ok = ok && dst[i] == n64[(start + i) ^ 3];
		CHECK(ok);
	}

	// ---- TMEM through LE16/LE32: same byte image and values as on little-endian
	{
		u64 tmem[2] = {};
		u16 * t16 = reinterpret_cast<u16*>(tmem);
		t16[0] = LE16(0x1234);
		const u8 * b = reinterpret_cast<const u8*>(tmem);
		CHECK(b[0] == 0x34 && b[1] == 0x12);
		CHECK(LE16(t16[0]) == 0x1234);
		CHECK((LE64(tmem[0]) & 0xFFFF) == 0x1234);
		u32 * t32 = reinterpret_cast<u32*>(tmem);
		t32[2] = LE32(0xAABBCCDD);
		CHECK(b[8] == 0xDD && b[11] == 0xAA);
	}

	// ---- gDP bitfield unions
	{
		gDPInfo::OtherMode om;
		om.h = 0x00300000u | (2u << 14) | (1u << 19);   // cycleType = 3, textureLUT = 2, texturePersp = 1
		om.l = 0x00000003u | (1u << 4) | (1u << 5);      // alphaCompare = 3, depthCompare, depthUpdate
		CHECK(om.cycleType == 3); CHECK(om.textureLUT == 2); CHECK(om.texturePersp == 1);
		CHECK(om.alphaCompare == 3); CHECK(om.depthCompare == 1); CHECK(om.depthUpdate == 1); CHECK(om.depthSource == 0);
		CHECK(om._u64 == ((u64(om.h) << 32) | om.l));
		CHECK(((om.h >> 10) & 3) == u32(om.bi_lerp1 + 2 * om.bi_lerp0));
		om._u64 = 0x00000cf00f0a0004ull;
		CHECK(om.h == 0x00000cf0u); CHECK(om.l == 0x0f0a0004u);

		gDPCombine c;
		c.muxs0 = 0x00FFFFFFu & ((0xAu << 20) | (0x15u << 15) | (0x3u << 12) | (5u << 9) | (0x9u << 5) | 0x11u);
		c.muxs1 = (0xCu << 28) | (0x6u << 24) | (0x2u << 21) | (0x7u << 18) | (0x1u << 15) | (0x3u << 12) | (4u << 9) | (5u << 6) | (6u << 3) | 1u;
		CHECK(c.saRGB0 == 0xA); CHECK(c.mRGB0 == 0x15); CHECK(c.saA0 == 3); CHECK(c.mA0 == 5); CHECK(c.saRGB1 == 9); CHECK(c.mRGB1 == 0x11);
		CHECK(c.sbRGB0 == 0xC); CHECK(c.sbRGB1 == 6); CHECK(c.saA1 == 2); CHECK(c.mA1 == 7); CHECK(c.aRGB0 == 1);
		CHECK(c.sbA0 == 3); CHECK(c.aA0 == 4); CHECK(c.aRGB1 == 5); CHECK(c.sbA1 == 6); CHECK(c.aA1 == 1);
		CHECK(c.mux == ((u64(c.muxs0) << 32) | c.muxs1));

		gDPTile tile;
		tile.cmt = 2; tile.cms = 1;
		CHECK(tile.clampt == 1); CHECK(tile.mirrort == 0); CHECK(tile.mirrors == 1); CHECK(tile.clamps == 0);
	}

	// ---- input plugin BUTTONS (bit positions as on little-endian)
	{
		BUTTONS k; k.Value = 0;
		k.A_BUTTON = 1; k.R_CBUTTON = 1; k.X_AXIS = -1; k.Y_AXIS = 0x12;
		CHECK(k.Value == ((0x12u << 24) | (0xFFu << 16) | 0x0100u | 0x0080u));
		k.Value = 0x00000001u;
		CHECK(k.R_DPAD == 1 && k.L_DPAD == 0);
	}

	// ---- 32-bit pixel union of ColorBufferToRDRAM (red in lowest byte of raw)
	{
		union RGBA { struct { N64_WORD4(u8 r, u8 g, u8 b, u8 a); }; u32 raw; } px;
		px.raw = 0xAABBCCDDu;
		CHECK(px.r == 0xDD); CHECK(px.g == 0xCC); CHECK(px.b == 0xBB); CHECK(px.a == 0xAA);
	}

	std::printf("%d checks passed, %d failed\n", g_ok, g_fail);
	return g_fail == 0 ? 0 : 1;
}
