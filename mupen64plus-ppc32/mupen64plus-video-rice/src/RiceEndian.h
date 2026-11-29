/*
 * Host endianness support for the Rice video plugin (big-endian port).
 *
 * The emulator core keeps N64 memory (RDRAM, DMEM, ROM header) as host-native
 * 32-bit words. Aligned 32-bit reads give the same value on every host; the
 * position of bytes and halfwords inside a word depends on the host:
 *   little-endian host: N64 byte a is at host byte a ^ 3, halfword at a ^ 2
 *   big-endian host:    N64 byte a is at host byte a
 * Rice keeps its palettes and RDRAM-derived buffers in the same layout.
 *
 * Porting rule: every value the plugin computes is identical on both hosts.
 * Only the borders are adjusted: the XOR constants below, the field order of
 * structs and bitfields overlaid on 32-bit N64 words (RICE_WORD*), and pixel
 * data handed to OpenGL.
 */
#ifndef RICE_ENDIAN_H
#define RICE_ENDIAN_H

#if defined(M64P_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#define RICE_BIG_ENDIAN 1
#endif

#ifdef RICE_BIG_ENDIAN
#define BYTE_XOR     0   /* byte address of an 8-bit value                 */
#define HALF_XOR     0   /* byte address of a 16-bit value                 */
#define HALFIDX_XOR  0   /* index into a u16 view                          */
#define LEIMG_XOR    3   /* host byte -> byte a little-endian host sees    */
#else
#define BYTE_XOR     3
#define HALF_XOR     2
#define HALFIDX_XOR  1
#define LEIMG_XOR    0
#endif

/* Little-endian XOR value v of a sub-word access into RDRAM-layout memory
 * -> value giving the same element on this host. v may also contain the
 * endian-independent odd-line swap (0x4 bytes / 0x2 u16 index). */
#define BXOR(v)   ((v) ^ LEIMG_XOR)          /* u8 element, byte address  */
#define HXOR(v)   ((v) ^ (LEIMG_XOR & 2))    /* u16 element, byte address */
#define HIXOR(v)  ((v) ^ (LEIMG_XOR >> 1))   /* u16 element, u16 index    */

/* Members of one 32-bit word (plain fields or bitfields), listed in
 * little-endian host order (LSB first, as Rice does); reversed on BE. */
#ifdef RICE_BIG_ENDIAN
#define RICE_WORD2(a, b)              b; a
#define RICE_WORD3(a, b, c)           c; b; a
#define RICE_WORD4(a, b, c, d)        d; c; b; a
#else
#define RICE_WORD2(a, b)              a; b
#define RICE_WORD3(a, b, c)           a; b; c
#define RICE_WORD4(a, b, c, d)        a; b; c; d
#endif

#ifdef __cplusplus
#include <stdint.h>
/* Pointer into a buffer of u32 pixels (A8R8G8B8 values) -> the byte a little-
 * endian host would write through the same pointer. For code that builds
 * pixels byte by byte (B, G, R, A). Buffers must be 4-byte aligned. */
static inline unsigned char *leImg8(unsigned char *p)
{
    return (unsigned char *)((uintptr_t)p ^ LEIMG_XOR);
}
#endif

#endif /* RICE_ENDIAN_H */
