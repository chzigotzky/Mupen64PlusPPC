#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

typedef unsigned char			u8;	/* unsigned  8-bit */
typedef unsigned short			u16;	/* unsigned 16-bit */
typedef unsigned int			u32;	/* unsigned 32-bit */
typedef unsigned long long		u64;	/* unsigned 64-bit */

typedef signed char			s8;	/* signed  8-bit */
typedef short				s16;	/* signed 16-bit */
typedef int				s32;	/* signed 32-bit */
typedef long long			s64;	/* signed 64-bit */

typedef volatile unsigned char		vu8;	/* unsigned  8-bit */
typedef volatile unsigned short		vu16;	/* unsigned 16-bit */
typedef volatile unsigned int		vu32;	/* unsigned 32-bit */
typedef volatile unsigned long long	vu64;	/* unsigned 64-bit */

typedef volatile signed char	vs8;	/* signed  8-bit */
typedef volatile short			vs16;	/* signed 16-bit */
typedef volatile int			vs32;	/* signed 32-bit */
typedef volatile long long		vs64;	/* signed 64-bit */

typedef float				f32;	/* single prec floating point */
typedef double				f64;	/* double prec floating point */

#ifndef TRUE
#define TRUE    1
#endif

#ifndef FALSE
#define FALSE   0
#endif

#ifndef NULL
#define NULL    0
#endif

#ifndef PLUGIN_PATH_SIZE
#define PLUGIN_PATH_SIZE 260
#endif

/*
 * Host endianness support.
 *
 * The emulator core keeps N64 memory (RDRAM, DMEM, IMEM, ROM header) as an
 * array of host-native 32-bit words. Aligned 32-bit reads therefore give the
 * same value on every host, but the position of bytes and halfwords inside a
 * word depends on the host byte order:
 *   little-endian host: N64 byte a is at host byte a ^ 3, halfword at a ^ 2
 *   big-endian host:    N64 byte a is at host byte a (no swizzle)
 *
 * Porting rule for big-endian hosts: every value computed by the plugin must
 * be identical to the value a little-endian host computes. Fixes are applied
 * only at the borders: sub-word access to N64 memory (the XOR constants below),
 * structs overlaid on N64 memory (N64_WORD* field order), buffers whose byte
 * image must match the little-endian one, such as TMEM (LE16/LE32/LE64), and
 * pixel data handed to OpenGL.
 */
#if defined(M64P_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) || \
	defined(__BIG_ENDIAN__) || defined(_BIG_ENDIAN)
#define GLIDEN64_BIG_ENDIAN 1
#endif

#ifdef GLIDEN64_BIG_ENDIAN
#define BYTE_XOR	0	/* byte address of an 8-bit value in N64 memory     */
#define HALF_XOR	0	/* byte address of a 16-bit value in N64 memory     */
#define HALFIDX_XOR	0	/* index into N64 memory viewed as a u16 array      */
#define LEIMG_XOR	3	/* host byte address -> byte a LE host would see    */
#define LEIMG_HALFIDX_XOR 1	/* u16 index -> halfword a LE host would see */

/* Fields of one 32-bit word of an N64 structure, written in little-endian
 * host order (as GLideN64 does); reversed on big-endian hosts. */
#define N64_WORD2(a, b)			b; a
#define N64_WORD3(a, b, c)		c; b; a
#define N64_WORD4(a, b, c, d)	d; c; b; a

static inline u16 LE16(u16 v) { return static_cast<u16>((v << 8) | (v >> 8)); }
static inline u32 LE32(u32 v) { return __builtin_bswap32(v); }
static inline u64 LE64(u64 v) { return __builtin_bswap64(v); }
#else
#define BYTE_XOR	3
#define HALF_XOR	2
#define HALFIDX_XOR	1
#define LEIMG_XOR	0
#define LEIMG_HALFIDX_XOR 0

#define N64_WORD2(a, b)			a; b
#define N64_WORD3(a, b, c)		a; b; c
#define N64_WORD4(a, b, c, d)	a; b; c; d

/* Value a little-endian host reads from / must write to a buffer whose byte
 * image has to be the same on all hosts (TMEM, CPU-side pixel buffers). */
static inline u16 LE16(u16 v) { return v; }
static inline u32 LE32(u32 v) { return v; }
static inline u64 LE64(u64 v) { return v; }
#endif

/* Pointer into N64 memory -> the location a little-endian host would access
 * through the same host pointer (for code that walks N64 memory positionally). */
static inline u16 * leImg16(u16 * p) { return reinterpret_cast<u16*>(reinterpret_cast<uintptr_t>(p) ^ (LEIMG_HALFIDX_XOR << 1)); }
static inline u8 * leImg8(u8 * p) { return reinterpret_cast<u8*>(reinterpret_cast<uintptr_t>(p) ^ LEIMG_XOR); }
static inline const u8 * leImg8(const u8 * p) { return reinterpret_cast<const u8*>(reinterpret_cast<uintptr_t>(p) ^ LEIMG_XOR); }

template <typename T>
class ValueKeeper
{
public:
	ValueKeeper(T& _obj, T _newVal)
		: m_obj(_obj)
		, m_val(_obj)
	{
		m_obj = _newVal;
	}

	~ValueKeeper()
	{
		m_obj = m_val;
	}

private:
	T & m_obj;
	T m_val;
};

#endif // TYPES_H
